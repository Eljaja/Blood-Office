#include <stddef.h>
#include <stdint.h>

#define PORTAL_PENDING 0
#define PORTAL_CANCELLED (-1)
#define PORTAL_FAILED (-2)

#ifdef __linux__
#include <dbus/dbus.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PORTAL_NAME "org.freedesktop.portal.Desktop"
#define PORTAL_PATH "/org/freedesktop/portal/desktop"
#define PORTAL_REQUEST "org.freedesktop.portal.Request"
#define PORTAL_URL_TIMEOUT_MS 5000

static struct {
    DBusConnection *bus;
    dbus_uint32_t call_serial;
    char request[512];
} g_dialog;

static DBusConnection *bus_open(void) {
    DBusConnection *bus = dbus_bus_get_private(DBUS_BUS_SESSION, NULL);
    if (bus) dbus_connection_set_exit_on_disconnect(bus, FALSE);
    return bus;
}

static void bus_close(DBusConnection *bus) {
    dbus_connection_close(bus);
    dbus_connection_unref(bus);
}

static void dialog_end(void) {
    if (g_dialog.bus) bus_close(g_dialog.bus);
    memset(&g_dialog, 0, sizeof g_dialog);
}

static char *text_dup(const uint8_t *text, size_t len) {
    char *copy = malloc(len + 1);
    if (!copy) return NULL;
    if (len) memcpy(copy, text, len);
    copy[len] = '\0';
    return copy;
}

static void option_open(DBusMessageIter *dict, DBusMessageIter *entry, DBusMessageIter *value,
                        const char *key, const char *signature) {
    dbus_message_iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, entry);
    dbus_message_iter_append_basic(entry, DBUS_TYPE_STRING, &key);
    dbus_message_iter_open_container(entry, DBUS_TYPE_VARIANT, signature, value);
}

static void option_close(DBusMessageIter *dict, DBusMessageIter *entry, DBusMessageIter *value) {
    dbus_message_iter_close_container(entry, value);
    dbus_message_iter_close_container(dict, entry);
}

static void option_string(DBusMessageIter *dict, const char *key, const char *text) {
    DBusMessageIter entry, value;
    option_open(dict, &entry, &value, key, "s");
    dbus_message_iter_append_basic(&value, DBUS_TYPE_STRING, &text);
    option_close(dict, &entry, &value);
}

static void option_path(DBusMessageIter *dict, const char *key, const char *path) {
    DBusMessageIter entry, value, bytes;
    option_open(dict, &entry, &value, key, "ay");
    dbus_message_iter_open_container(&value, DBUS_TYPE_ARRAY, "y", &bytes);
    dbus_message_iter_append_fixed_array(&bytes, DBUS_TYPE_BYTE, &path, (int)strlen(path) + 1);
    dbus_message_iter_close_container(&value, &bytes);
    option_close(dict, &entry, &value);
}

static void filter_open(DBusMessageIter *filters, DBusMessageIter *filter, DBusMessageIter *globs, const char *name) {
    dbus_message_iter_open_container(filters, DBUS_TYPE_STRUCT, NULL, filter);
    dbus_message_iter_append_basic(filter, DBUS_TYPE_STRING, &name);
    dbus_message_iter_open_container(filter, DBUS_TYPE_ARRAY, "(us)", globs);
}

static void filter_glob(DBusMessageIter *globs, const char *glob) {
    DBusMessageIter item;
    dbus_uint32_t kind = 0;
    dbus_message_iter_open_container(globs, DBUS_TYPE_STRUCT, NULL, &item);
    dbus_message_iter_append_basic(&item, DBUS_TYPE_UINT32, &kind);
    dbus_message_iter_append_basic(&item, DBUS_TYPE_STRING, &glob);
    dbus_message_iter_close_container(globs, &item);
}

static void filter_close(DBusMessageIter *filters, DBusMessageIter *filter, DBusMessageIter *globs) {
    dbus_message_iter_close_container(filter, globs);
    dbus_message_iter_close_container(filters, filter);
}

static char ascii_upper(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c; }

static void option_filters(DBusMessageIter *dict, const char *exts) {
    DBusMessageIter entry, value, filters, filter, globs;
    option_open(dict, &entry, &value, "filters", "a(sa(us))");
    dbus_message_iter_open_container(&value, DBUS_TYPE_ARRAY, "(sa(us))", &filters);
    filter_open(&filters, &filter, &globs, "Supported files");
    for (const char *at = exts; *at;) {
        size_t len = strcspn(at, "\n");
        char glob[32];
        if (len && len < sizeof glob - 2) {
            snprintf(glob, sizeof glob, "*.%.*s", (int)len, at);
            filter_glob(&globs, glob);
            for (char *c = glob; *c; c++) *c = ascii_upper(*c);
            filter_glob(&globs, glob);
        }
        at += len;
        if (*at) at++;
    }
    filter_close(&filters, &filter, &globs);
    filter_open(&filters, &filter, &globs, "All files");
    filter_glob(&globs, "*");
    filter_close(&filters, &filter, &globs);
    dbus_message_iter_close_container(&value, &filters);
    option_close(dict, &entry, &value);
}

static bool request_watch(DBusConnection *bus, const char *token) {
    const char *name = dbus_bus_get_unique_name(bus);
    char sender[128];
    size_t n = 0;
    if (!name) return false;
    for (const char *c = name + 1; *c && n < sizeof sender - 1; c++) sender[n++] = *c == '.' ? '_' : *c;
    sender[n] = '\0';
    snprintf(g_dialog.request, sizeof g_dialog.request, PORTAL_PATH "/request/%s/%s", sender, token);
    DBusError error = DBUS_ERROR_INIT;
    dbus_bus_add_match(bus, "type='signal',interface='" PORTAL_REQUEST "',member='Response'", &error);
    if (!dbus_error_is_set(&error)) {
        dbus_bus_add_match(bus, "type='signal',sender='org.freedesktop.DBus',member='NameOwnerChanged',arg0='" PORTAL_NAME "'", &error);
    }
    bool ok = !dbus_error_is_set(&error);
    dbus_error_free(&error);
    return ok;
}

static bool dialog_send(bool save, const char *title, const char *accept, const char *exts, const char *folder, const char *name) {
    const char *token = "bloodoffice";
    const char *parent = "";
    if (!request_watch(g_dialog.bus, token)) return false;
    DBusMessage *call = dbus_message_new_method_call(PORTAL_NAME, PORTAL_PATH, "org.freedesktop.portal.FileChooser", save ? "SaveFile" : "OpenFile");
    if (!call) return false;
    DBusMessageIter args, options;
    dbus_message_iter_init_append(call, &args);
    dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &parent);
    dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &title);
    dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY, "{sv}", &options);
    option_string(&options, "handle_token", token);
    option_string(&options, "accept_label", accept);
    option_filters(&options, exts);
    if (*folder) option_path(&options, "current_folder", folder);
    if (save) option_string(&options, "current_name", name);
    dbus_message_iter_close_container(&args, &options);
    bool sent = dbus_connection_send(g_dialog.bus, call, &g_dialog.call_serial);
    dbus_message_unref(call);
    if (sent) dbus_connection_flush(g_dialog.bus);
    return sent;
}

int32_t blood_office_portal_start(int32_t save, const uint8_t *title, size_t title_len, const uint8_t *accept, size_t accept_len,
                                  const uint8_t *exts, size_t exts_len, const uint8_t *folder, size_t folder_len,
                                  const uint8_t *name, size_t name_len) {
    if (g_dialog.bus) return PORTAL_FAILED;
    g_dialog.bus = bus_open();
    if (!g_dialog.bus) return PORTAL_FAILED;
    char *text[5] = {text_dup(title, title_len), text_dup(accept, accept_len), text_dup(exts, exts_len),
                     text_dup(folder, folder_len), text_dup(name, name_len)};
    bool ok = text[0] && text[1] && text[2] && text[3] && text[4] &&
              dialog_send(save != 0, text[0], text[1], text[2], text[3], text[4]);
    for (size_t i = 0; i < 5; i++) free(text[i]);
    if (ok) return PORTAL_PENDING;
    dialog_end();
    return PORTAL_FAILED;
}

static int64_t response_read(DBusMessage *message, uint8_t *out, size_t cap) {
    DBusMessageIter args, dict;
    dbus_uint32_t code = 2;
    if (!dbus_message_has_signature(message, "ua{sv}")) return PORTAL_FAILED;
    dbus_message_iter_init(message, &args);
    dbus_message_iter_get_basic(&args, &code);
    if (code == 1) return PORTAL_CANCELLED;
    if (code != 0) return PORTAL_FAILED;
    dbus_message_iter_next(&args);
    for (dbus_message_iter_recurse(&args, &dict); dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY; dbus_message_iter_next(&dict)) {
        DBusMessageIter entry, value, uris;
        const char *key, *uri;
        dbus_message_iter_recurse(&dict, &entry);
        dbus_message_iter_get_basic(&entry, &key);
        if (strcmp(key, "uris") != 0) continue;
        dbus_message_iter_next(&entry);
        dbus_message_iter_recurse(&entry, &value);
        if (dbus_message_iter_get_arg_type(&value) != DBUS_TYPE_ARRAY || dbus_message_iter_get_element_type(&value) != DBUS_TYPE_STRING) break;
        dbus_message_iter_recurse(&value, &uris);
        if (dbus_message_iter_get_arg_type(&uris) != DBUS_TYPE_STRING) break;
        dbus_message_iter_get_basic(&uris, &uri);
        size_t len = strlen(uri);
        if (len == 0 || len > cap) break;
        memcpy(out, uri, len);
        return (int64_t)len;
    }
    return PORTAL_FAILED;
}

static int64_t dialog_handle(DBusMessage *message, uint8_t *out, size_t cap) {
    int type = dbus_message_get_type(message);
    if (type == DBUS_MESSAGE_TYPE_ERROR && dbus_message_get_reply_serial(message) == g_dialog.call_serial) return PORTAL_FAILED;
    if (type != DBUS_MESSAGE_TYPE_SIGNAL) return PORTAL_PENDING;
    if (dbus_message_is_signal(message, PORTAL_REQUEST, "Response") && dbus_message_has_path(message, g_dialog.request)) {
        return response_read(message, out, cap);
    }
    if (dbus_message_is_signal(message, DBUS_INTERFACE_DBUS, "NameOwnerChanged")) {
        const char *name, *old_owner, *new_owner;
        if (dbus_message_get_args(message, NULL, DBUS_TYPE_STRING, &name, DBUS_TYPE_STRING, &old_owner, DBUS_TYPE_STRING, &new_owner, DBUS_TYPE_INVALID) &&
            strcmp(name, PORTAL_NAME) == 0 && *old_owner) return PORTAL_FAILED;
    }
    return PORTAL_PENDING;
}

int64_t blood_office_portal_poll(uint8_t *out, size_t cap) {
    if (!g_dialog.bus) return PORTAL_FAILED;
    int64_t result = PORTAL_PENDING;
    if (!dbus_connection_read_write(g_dialog.bus, 0)) result = PORTAL_FAILED;
    DBusMessage *message;
    while (result == PORTAL_PENDING && (message = dbus_connection_pop_message(g_dialog.bus))) {
        result = dialog_handle(message, out, cap);
        dbus_message_unref(message);
    }
    if (result != PORTAL_PENDING) dialog_end();
    return result;
}

void blood_office_portal_cancel(void) {
    if (!g_dialog.bus) return;
    DBusMessage *call = dbus_message_new_method_call(PORTAL_NAME, g_dialog.request, PORTAL_REQUEST, "Close");
    if (call) {
        dbus_message_set_no_reply(call, TRUE);
        dbus_connection_send(g_dialog.bus, call, NULL);
        dbus_connection_flush(g_dialog.bus);
        dbus_message_unref(call);
    }
    dialog_end();
}

int32_t blood_office_portal_open_url(const uint8_t *url, size_t url_len) {
    DBusConnection *bus = bus_open();
    if (!bus) return PORTAL_FAILED;
    bool ok = false;
    const char *parent = "";
    char *text = text_dup(url, url_len);
    DBusMessage *call = dbus_message_new_method_call(PORTAL_NAME, PORTAL_PATH, "org.freedesktop.portal.OpenURI", "OpenURI");
    if (text && call) {
        DBusMessageIter args, options;
        const char *uri = text;
        dbus_message_iter_init_append(call, &args);
        dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &parent);
        dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &uri);
        dbus_message_iter_open_container(&args, DBUS_TYPE_ARRAY, "{sv}", &options);
        dbus_message_iter_close_container(&args, &options);
        DBusMessage *reply = dbus_connection_send_with_reply_and_block(bus, call, PORTAL_URL_TIMEOUT_MS, NULL);
        ok = reply != NULL;
        if (reply) dbus_message_unref(reply);
    }
    if (call) dbus_message_unref(call);
    free(text);
    bus_close(bus);
    return ok ? 0 : PORTAL_FAILED;
}
#else
int32_t blood_office_portal_start(int32_t save, const uint8_t *title, size_t title_len, const uint8_t *accept, size_t accept_len,
                                  const uint8_t *exts, size_t exts_len, const uint8_t *folder, size_t folder_len,
                                  const uint8_t *name, size_t name_len) {
    (void)save; (void)title; (void)title_len; (void)accept; (void)accept_len; (void)exts; (void)exts_len;
    (void)folder; (void)folder_len; (void)name; (void)name_len;
    return PORTAL_FAILED;
}
int64_t blood_office_portal_poll(uint8_t *out, size_t cap) { (void)out; (void)cap; return PORTAL_FAILED; }
void blood_office_portal_cancel(void) {}
int32_t blood_office_portal_open_url(const uint8_t *url, size_t url_len) { (void)url; (void)url_len; return PORTAL_FAILED; }
#endif

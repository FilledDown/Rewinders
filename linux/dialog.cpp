// profile picture file picker for linux. gtk's own chooser, linked only into the linux build.
#include <gtk/gtk.h>
#include <cstdio>
#include <initializer_list>

extern "C" int rw_pick_file(const char* title, char* out, int cap) {
    if (!gtk_init_check(nullptr, nullptr)) return 0;
    GtkWidget* d = gtk_file_chooser_dialog_new(title, nullptr, GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, nullptr);
    GtkFileFilter* f = gtk_file_filter_new();
    gtk_file_filter_set_name(f, "Pictures (PNG, JPEG, BMP)");
    for (const char* p : {"*.png", "*.jpg", "*.jpeg", "*.bmp"}) gtk_file_filter_add_pattern(f, p);
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
    int ok = 0;
    if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char* fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        if (fn) { snprintf(out, cap, "%s", fn); g_free(fn); ok = 1; }
    }
    gtk_widget_destroy(d);
    while (gtk_events_pending()) gtk_main_iteration();
    return ok;
}

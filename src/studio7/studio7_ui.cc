#include <adwaita.h>
#include <gio/gio.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "studio7/studio7_app.h"
#include "studio7/studio7_paths.h"
#include "studio7/studio7_release.h"

namespace ronux::studio7 {
namespace {

enum class UiAction {
  kCheck,
  kInstall,
  kOpen,
  kRemove,
  kRefresh,
};

struct UiState {
  StudioApp* app = nullptr;
  std::string arguments;
  GMainLoop* loop = nullptr;
  AdwWindow* window = nullptr;
  GtkLabel* status = nullptr;
  GtkLabel* detail = nullptr;
  GtkProgressBar* progress = nullptr;
  GtkTextView* log_view = nullptr;
  GtkTextBuffer* log_buffer = nullptr;
  GtkButton* open_button = nullptr;
  GtkButton* install_button = nullptr;
  std::atomic<bool> busy{false};
  std::atomic<bool> alive{true};
  CancelToken cancel;
  std::thread worker;
};

enum class MessageKind {
  kStatus,
  kProgress,
  kLog,
  kDone,
};

struct UiMessage {
  UiState* ui = nullptr;
  MessageKind kind = MessageKind::kStatus;
  std::string text;
  double fraction = 0.0;
  bool success = false;
  UiAction action = UiAction::kCheck;
};

struct SettingsWidgets {
  UiState* ui = nullptr;
  StudioConfig draft;
  AdwSwitchRow* automatic = nullptr;
  AdwSwitchRow* links = nullptr;
  AdwEntryRow* binary = nullptr;
  AdwEntryRow* prefix = nullptr;
  AdwEntryRow* debug = nullptr;
  AdwComboRow* renderer = nullptr;
  AdwActionRow* arrow = nullptr;
  AdwActionRow* hand = nullptr;
  AdwActionRow* font = nullptr;
  AdwActionRow* icon = nullptr;
};

struct ModPicker {
  UiState* ui = nullptr;
  AdwActionRow* row = nullptr;
  std::string* target = nullptr;
};

void Post(UiState* ui, UiMessage message) {
  if (ui == nullptr || !ui->alive.load()) return;
  g_main_context_invoke(
      nullptr,
      [](gpointer data) -> gboolean {
        std::unique_ptr<UiMessage> message(static_cast<UiMessage*>(data));
        UiState* ui = message->ui;
        if (ui == nullptr || !ui->alive.load()) return G_SOURCE_REMOVE;
        switch (message->kind) {
          case MessageKind::kStatus:
            gtk_label_set_text(ui->status, message->text.c_str());
            break;
          case MessageKind::kProgress:
            if (message->fraction < 0.0) {
              gtk_progress_bar_pulse(ui->progress);
            } else {
              gtk_progress_bar_set_fraction(
                  ui->progress,
                  message->fraction < 0.0 ? 0.0
                                          : (message->fraction > 1.0
                                                 ? 1.0
                                                 : message->fraction));
            }
            gtk_label_set_text(ui->status, message->text.c_str());
            break;
          case MessageKind::kLog: {
            GtkTextIter end;
            gtk_text_buffer_get_end_iter(ui->log_buffer, &end);
            gtk_text_buffer_insert(ui->log_buffer, &end, message->text.c_str(),
                                   -1);
            gtk_text_buffer_insert(ui->log_buffer, &end, "\n", 1);
            gtk_text_buffer_get_end_iter(ui->log_buffer, &end);
            gtk_text_view_scroll_to_iter(ui->log_view, &end, 0.0, FALSE, 0.0,
                                         0.0);
            break;
          }
          case MessageKind::kDone:
            gtk_progress_bar_set_fraction(ui->progress, 1.0);
            gtk_label_set_text(ui->status,
                               message->success ? "Done." : "Could not finish.");
            if (!message->success && !message->text.empty()) {
              AdwDialog* alert =
                  adw_alert_dialog_new("Ronux Studio", message->text.c_str());
              adw_alert_dialog_add_response(ADW_ALERT_DIALOG(alert), "close",
                                            "Close");
              adw_alert_dialog_set_default_response(ADW_ALERT_DIALOG(alert),
                                                    "close");
              adw_dialog_present(alert, GTK_WIDGET(ui->window));
            }
            break;
        }
        return G_SOURCE_REMOVE;
      },
      new UiMessage(std::move(message)));
}

void SetBusy(UiState* ui, bool busy) {
  ui->busy.store(busy);
  gtk_widget_set_sensitive(GTK_WIDGET(ui->open_button), !busy);
  gtk_widget_set_sensitive(GTK_WIDGET(ui->install_button), !busy);
}

void DoWork(UiState* ui, UiAction action) {
  std::string error;
  bool success = false;
  switch (action) {
    case UiAction::kCheck: {
      StudioRelease release;
      const StudioCheckResult result =
          ui->app->CheckLatest(&release, true, &error);
      success = result != StudioCheckResult::kFailed;
      if (success) {
        std::string text;
        if (result == StudioCheckResult::kCurrent) {
          text = "Roblox Studio is up to date (" + release.name + ").";
        } else if (result == StudioCheckResult::kRefused) {
          text = "Roblox Studio " + release.name +
                 " is available but was refused after an earlier failure.";
        } else {
          text = "Roblox Studio " + release.name + " is available";
          if (release.download_bytes > 0) {
            text += " (" + std::to_string(release.download_bytes /
                                          (1024U * 1024U)) +
                    " MiB)";
          }
          text += ".";
        }
        UiMessage message;
        message.ui = ui;
        message.kind = MessageKind::kStatus;
        message.text = text;
        Post(ui, std::move(message));
      }
      break;
    }
    case UiAction::kInstall: {
      auto last_report = std::chrono::steady_clock::now();
      const ProgressCallback progress =
          [ui, last_report](double fraction,
                            const std::string& message) mutable {
            const auto now = std::chrono::steady_clock::now();
            if (now - last_report < std::chrono::milliseconds(120) &&
                fraction >= 0.0) {
              return;
            }
            last_report = now;
            UiMessage update;
            update.ui = ui;
            update.kind = MessageKind::kProgress;
            update.fraction = fraction;
            update.text = message;
            Post(ui, std::move(update));
          };
      success = ui->app->InstallLatest(ui->cancel, progress, &error);
      break;
    }
    case UiAction::kOpen:
      success = ui->app->Open(ui->arguments, &error);
      break;
    case UiAction::kRemove:
      success = ui->app->Remove(&error);
      break;
    case UiAction::kRefresh:
      success = ui->app->RefreshLinks(&error);
      break;
  }
  if (ui->cancel.Cancelled()) error = "stopped";
  UiMessage message;
  message.ui = ui;
  message.kind = MessageKind::kDone;
  message.success = success;
  message.text = error;
  message.action = action;
  Post(ui, std::move(message));
}

void StartWork(UiState* ui, UiAction action) {
  if (ui == nullptr || ui->busy.exchange(true)) return;
  if (ui->worker.joinable()) ui->worker.join();
  ui->cancel.cancelled.store(false);
  SetBusy(ui, true);
  gtk_progress_bar_set_fraction(ui->progress, 0.0);
  UiMessage message;
  message.ui = ui;
  message.kind = MessageKind::kStatus;
  message.text = "Working...";
  Post(ui, std::move(message));
  ui->worker = std::thread(DoWork, ui, action);
}

gboolean OnCloseRequest(GtkWindow*, gpointer data) {
  auto* ui = static_cast<UiState*>(data);
  ui->alive.store(false);
  ui->cancel.Cancel();
  if (ui->worker.joinable()) ui->worker.join();
  g_main_loop_quit(ui->loop);
  return FALSE;
}

void OnOpenClicked(GtkButton*, gpointer data) {
  StartWork(static_cast<UiState*>(data), UiAction::kOpen);
}

void OnInstallClicked(GtkButton*, gpointer data) {
  StartWork(static_cast<UiState*>(data), UiAction::kInstall);
}

void OnCheckClicked(GtkButton*, gpointer data) {
  StartWork(static_cast<UiState*>(data), UiAction::kCheck);
}

void OnRemoveClicked(GtkButton*, gpointer data) {
  auto* ui = static_cast<UiState*>(data);
  AdwDialog* alert = adw_alert_dialog_new(
      "Remove Roblox Studio?",
      "This deletes downloaded versions, downloads and the Wine prefix. "
      "Your settings and Mods folder are kept.");
  adw_alert_dialog_add_response(ADW_ALERT_DIALOG(alert), "cancel", "Cancel");
  adw_alert_dialog_add_response(ADW_ALERT_DIALOG(alert), "remove", "Remove");
  adw_alert_dialog_set_default_response(ADW_ALERT_DIALOG(alert), "cancel");
  adw_alert_dialog_set_close_response(ADW_ALERT_DIALOG(alert), "cancel");
  g_signal_connect(
      alert, "response",
      G_CALLBACK(+[](AdwAlertDialog*, const char* response, gpointer opaque) {
        if (std::string(response) == "remove") {
          StartWork(static_cast<UiState*>(opaque), UiAction::kRemove);
        }
      }),
      ui);
  adw_dialog_present(alert, GTK_WIDGET(ui->window));
}

void OnModChosen(GObject* source, GAsyncResult* result, gpointer data) {
  std::unique_ptr<ModPicker> picker(static_cast<ModPicker*>(data));
  GFile* file =
      gtk_file_dialog_open_finish(GTK_FILE_DIALOG(source), result, nullptr);
  if (file == nullptr) return;
  char* path = g_file_get_path(file);
  if (path != nullptr && picker->target != nullptr && picker->row != nullptr) {
    *picker->target = path;
    adw_action_row_set_subtitle(picker->row, path);
    g_free(path);
  }
  g_object_unref(file);
}

void OnChooseMod(GtkButton*, gpointer data) {
  std::unique_ptr<ModPicker> picker(static_cast<ModPicker*>(data));
  GtkFileDialog* dialog = gtk_file_dialog_new();
  gtk_file_dialog_set_title(dialog, "Choose a mod file");
  gtk_file_dialog_open(dialog, GTK_WINDOW(picker->ui->window), nullptr,
                       OnModChosen, picker.release());
}

void AddModRow(AdwPreferencesGroup* group, UiState* ui, const char* title,
               std::string* target, SettingsWidgets* settings,
               AdwActionRow** row_out) {
  AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
  adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
  adw_action_row_set_subtitle(row, target->empty() ? "Not set" : target->c_str());
  GtkButton* button = GTK_BUTTON(gtk_button_new_with_label("Choose..."));
  gtk_widget_set_valign(GTK_WIDGET(button), GTK_ALIGN_CENTER);
  auto* picker = new ModPicker{ui, row, target};
  g_signal_connect(button, "clicked", G_CALLBACK(OnChooseMod), picker);
  adw_action_row_add_suffix(row, GTK_WIDGET(button));
  adw_preferences_group_add(group, GTK_WIDGET(row));
  *row_out = row;
}

void OnSettingsClosed(AdwDialog*, gpointer data) {
  std::unique_ptr<SettingsWidgets> settings(static_cast<SettingsWidgets*>(data));
  SettingsWidgets& values = *settings;
  values.draft.automatic_updates = adw_switch_row_get_active(values.automatic);
  values.draft.register_links = adw_switch_row_get_active(values.links);
  const auto text = [](AdwEntryRow* row) {
    return std::string(gtk_editable_get_text(GTK_EDITABLE(row)));
  };
  values.draft.wine_binary = text(values.binary);
  values.draft.wine_prefix = text(values.prefix);
  values.draft.wine_debug = text(values.debug);
  const guint selected = adw_combo_row_get_selected(values.renderer);
  values.draft.renderer = selected == 1 ? "vulkan"
                          : selected == 2 ? "opengl"
                                          : "auto";
  (void)values.arrow;
  (void)values.hand;
  (void)values.font;
  (void)values.icon;

  std::string error;
  values.ui->app->MutableConfig() = values.draft;
  if (!values.ui->app->SaveConfig(&error) && !error.empty()) {
    UiMessage message;
    message.ui = values.ui;
    message.kind = MessageKind::kLog;
    message.text = "Settings: " + error;
    Post(values.ui, std::move(message));
  }
  UiMessage message;
  message.ui = values.ui;
  message.kind = MessageKind::kStatus;
  message.text = values.ui->app->DescribeStatus();
  Post(values.ui, std::move(message));
}

void OnSettingsClicked(GtkButton*, gpointer data) {
  auto* ui = static_cast<UiState*>(data);
  auto* settings = new SettingsWidgets{ui, ui->app->Config()};
  AdwPreferencesDialog* dialog = ADW_PREFERENCES_DIALOG(
      adw_preferences_dialog_new());
  AdwPreferencesPage* page =
      ADW_PREFERENCES_PAGE(adw_preferences_page_new());
  adw_preferences_page_set_title(page, "Ronux Studio Settings");
  adw_preferences_dialog_add(dialog, page);

  AdwPreferencesGroup* group = ADW_PREFERENCES_GROUP(adw_preferences_group_new());
  adw_preferences_group_set_title(group, "Updates and links");
  settings->automatic = ADW_SWITCH_ROW(adw_switch_row_new());
  adw_preferences_row_set_title(ADW_PREFERENCES_ROW(settings->automatic),
                                "Download new Studio versions automatically");
  adw_switch_row_set_active(settings->automatic,
                            settings->draft.automatic_updates);
  adw_preferences_group_add(group, GTK_WIDGET(settings->automatic));
  settings->links = ADW_SWITCH_ROW(adw_switch_row_new());
  adw_preferences_row_set_title(ADW_PREFERENCES_ROW(settings->links),
                                "Handle roblox-studio links");
  adw_switch_row_set_active(settings->links, settings->draft.register_links);
  adw_preferences_group_add(group, GTK_WIDGET(settings->links));
  adw_preferences_page_add(page, group);

  group = ADW_PREFERENCES_GROUP(adw_preferences_group_new());
  adw_preferences_group_set_title(group, "Wine");
  settings->binary = ADW_ENTRY_ROW(adw_entry_row_new());
  adw_preferences_row_set_title(ADW_PREFERENCES_ROW(settings->binary),
                                "Wine binary");
  gtk_editable_set_text(GTK_EDITABLE(settings->binary),
                        settings->draft.wine_binary.c_str());
  adw_preferences_group_add(group, GTK_WIDGET(settings->binary));
  settings->prefix = ADW_ENTRY_ROW(adw_entry_row_new());
  adw_preferences_row_set_title(ADW_PREFERENCES_ROW(settings->prefix),
                                "Wine prefix");
  gtk_editable_set_text(GTK_EDITABLE(settings->prefix),
                        settings->draft.wine_prefix.c_str());
  adw_preferences_group_add(group, GTK_WIDGET(settings->prefix));
  settings->debug = ADW_ENTRY_ROW(adw_entry_row_new());
  adw_preferences_row_set_title(ADW_PREFERENCES_ROW(settings->debug),
                                "WINEDEBUG");
  gtk_editable_set_text(GTK_EDITABLE(settings->debug),
                        settings->draft.wine_debug.c_str());
  adw_preferences_group_add(group, GTK_WIDGET(settings->debug));
  settings->renderer = ADW_COMBO_ROW(adw_combo_row_new());
  adw_preferences_row_set_title(ADW_PREFERENCES_ROW(settings->renderer),
                                "Renderer");
  GtkStringList* renderers = gtk_string_list_new(nullptr);
  gtk_string_list_append(renderers, "Auto");
  gtk_string_list_append(renderers, "Vulkan / DXVK");
  gtk_string_list_append(renderers, "OpenGL / wined3d");
  adw_combo_row_set_model(settings->renderer, G_LIST_MODEL(renderers));
  adw_combo_row_set_selected(settings->renderer,
                             settings->draft.renderer == "vulkan" ? 1
                             : settings->draft.renderer == "opengl" ? 2
                                                                    : 0);
  adw_preferences_group_add(group, GTK_WIDGET(settings->renderer));
  adw_preferences_page_add(page, group);

  group = ADW_PREFERENCES_GROUP(adw_preferences_group_new());
  adw_preferences_group_set_title(group, "Mods");
  AddModRow(group, ui, "Arrow cursor", &settings->draft.arrow_cursor, settings,
            &settings->arrow);
  AddModRow(group, ui, "Hand cursor", &settings->draft.hand_cursor, settings,
            &settings->hand);
  AddModRow(group, ui, "Toolbar font", &settings->draft.font, settings,
            &settings->font);
  AddModRow(group, ui, "Window icon", &settings->draft.icon, settings,
            &settings->icon);
  adw_preferences_page_add(page, group);

  g_signal_connect(dialog, "closed", G_CALLBACK(OnSettingsClosed), settings);
  adw_dialog_present(ADW_DIALOG(dialog), GTK_WIDGET(ui->window));
}

void OnAboutClicked(GtkButton*, gpointer data) {
  auto* ui = static_cast<UiState*>(data);
  AdwDialog* about = ADW_DIALOG(adw_about_dialog_new());
  AdwAboutDialog* dialog = ADW_ABOUT_DIALOG(about);
  adw_about_dialog_set_application_name(dialog, "Ronux Studio");
  adw_about_dialog_set_version(dialog, kStudio7Version);
  adw_about_dialog_set_developer_name(dialog, "Zeph");
  adw_about_dialog_set_license_type(dialog, GTK_LICENSE_APACHE_2_0);
  adw_about_dialog_set_website(dialog, "https://github.com/Zephkek/Blox7");
  adw_about_dialog_set_comments(
      dialog, "Roblox Studio on Linux through the Windows Studio payload and Wine.");
  adw_dialog_present(about, GTK_WIDGET(ui->window));
}

GtkWidget* BuildWindow(UiState* ui) {
  GtkWidget* window = adw_window_new();
  ui->window = ADW_WINDOW(window);
  gtk_window_set_title(GTK_WINDOW(window), "Ronux Studio");
  gtk_window_set_default_size(GTK_WINDOW(window), 660, 600);
  g_signal_connect(window, "close-request", G_CALLBACK(OnCloseRequest), ui);

  AdwToolbarView* toolbar = ADW_TOOLBAR_VIEW(adw_toolbar_view_new());
  GtkWidget* header = adw_header_bar_new();
  GtkWidget* title = gtk_label_new("Ronux Studio");
  gtk_widget_add_css_class(title, "title");
  adw_header_bar_set_title_widget(ADW_HEADER_BAR(header), title);
  GtkWidget* menu_button =
      gtk_menu_button_new();
  gtk_button_set_icon_name(GTK_BUTTON(menu_button), "open-menu-symbolic");
  GMenu* menu = g_menu_new();
  g_menu_append(menu, "Settings", "win.settings");
  g_menu_append(menu, "Check for updates", "win.check");
  g_menu_append(menu, "About Ronux Studio", "win.about");
  g_menu_append(menu, "Remove Roblox Studio", "win.remove");
  gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(menu_button),
                                 G_MENU_MODEL(menu));
  g_object_unref(menu);
  adw_header_bar_pack_end(ADW_HEADER_BAR(header), menu_button);
  adw_toolbar_view_add_top_bar(toolbar, header);

  const GActionEntry actions[] = {
      {"settings",
       [](GSimpleAction*, GVariant*, gpointer data) {
         OnSettingsClicked(nullptr, data);
       },
       nullptr, nullptr, nullptr, {}},
      {"check",
       [](GSimpleAction*, GVariant*, gpointer data) {
         StartWork(static_cast<UiState*>(data), UiAction::kCheck);
       },
       nullptr, nullptr, nullptr, {}},
      {"about",
       [](GSimpleAction*, GVariant*, gpointer data) {
         OnAboutClicked(nullptr, data);
       },
       nullptr, nullptr, nullptr, {}},
      {"remove",
       [](GSimpleAction*, GVariant*, gpointer data) {
         OnRemoveClicked(nullptr, data);
       },
       nullptr, nullptr, nullptr, {}},
  };
  g_action_map_add_action_entries(G_ACTION_MAP(window), actions,
                                  G_N_ELEMENTS(actions), ui);

  GtkWidget* content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
  gtk_widget_set_margin_start(content, 24);
  gtk_widget_set_margin_end(content, 24);
  gtk_widget_set_margin_top(content, 20);
  gtk_widget_set_margin_bottom(content, 20);

  ui->status = GTK_LABEL(gtk_label_new(ui->app->DescribeStatus().c_str()));
  gtk_widget_add_css_class(GTK_WIDGET(ui->status), "title-2");
  gtk_label_set_wrap(ui->status, TRUE);
  gtk_label_set_xalign(ui->status, 0.0);
  gtk_box_append(GTK_BOX(content), GTK_WIDGET(ui->status));

  ui->detail = GTK_LABEL(gtk_label_new(
      "Runs Roblox Studio's Windows build through Wine."));
  gtk_label_set_xalign(ui->detail, 0.0);
  gtk_box_append(GTK_BOX(content), GTK_WIDGET(ui->detail));

  ui->progress = GTK_PROGRESS_BAR(gtk_progress_bar_new());
  gtk_progress_bar_set_fraction(ui->progress, 0.0);
  gtk_box_append(GTK_BOX(content), GTK_WIDGET(ui->progress));

  GtkWidget* buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  ui->open_button = GTK_BUTTON(gtk_button_new_with_label("Open Studio"));
  gtk_widget_add_css_class(GTK_WIDGET(ui->open_button), "suggested-action");
  g_signal_connect(ui->open_button, "clicked", G_CALLBACK(OnOpenClicked), ui);
  gtk_box_append(GTK_BOX(buttons), GTK_WIDGET(ui->open_button));
  ui->install_button = GTK_BUTTON(gtk_button_new_with_label("Install / Update"));
  g_signal_connect(ui->install_button, "clicked",
                   G_CALLBACK(OnInstallClicked), ui);
  gtk_box_append(GTK_BOX(buttons), GTK_WIDGET(ui->install_button));
  GtkWidget* check_button = gtk_button_new_with_label("Check");
  g_signal_connect(check_button, "clicked", G_CALLBACK(OnCheckClicked), ui);
  gtk_box_append(GTK_BOX(buttons), check_button);
  gtk_box_append(GTK_BOX(content), buttons);

  GtkWidget* log_frame = gtk_frame_new("Log");
  ui->log_view = GTK_TEXT_VIEW(gtk_text_view_new());
  gtk_text_view_set_editable(ui->log_view, FALSE);
  gtk_text_view_set_cursor_visible(ui->log_view, FALSE);
  gtk_text_view_set_monospace(ui->log_view, TRUE);
  ui->log_buffer = gtk_text_view_get_buffer(ui->log_view);
  const std::string log = ReadLogTail(ui->app->Paths(), 200);
  gtk_text_buffer_set_text(ui->log_buffer, log.c_str(), -1);
  GtkWidget* log_scroll = gtk_scrolled_window_new();
  gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(log_scroll),
                                GTK_WIDGET(ui->log_view));
  gtk_widget_set_vexpand(log_scroll, TRUE);
  gtk_frame_set_child(GTK_FRAME(log_frame), log_scroll);
  gtk_box_append(GTK_BOX(content), log_frame);

  adw_toolbar_view_set_content(toolbar, content);
  adw_window_set_content(ADW_WINDOW(window), GTK_WIDGET(toolbar));
  return window;
}

}  // namespace

int RunStudioUi(StudioApp* app, std::string_view arguments) {
  g_set_application_name("Ronux Studio");
  if (!gtk_init_check()) return 1;
  adw_init();

  UiState ui;
  ui.app = app;
  ui.arguments = arguments;
  ui.loop = g_main_loop_new(nullptr, FALSE);
  GtkWidget* window = BuildWindow(&ui);
  gtk_window_present(GTK_WINDOW(window));
  g_main_loop_run(ui.loop);
  g_main_loop_unref(ui.loop);
  return 0;
}

}  // namespace ronux::studio7

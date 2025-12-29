#include <gtkmm.h>
#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <sstream>
#include <ctime>
#include <iomanip>
#include <memory>

const std::string DIARY_FILE = "diary.txt";
const std::string PASSWORD_FILE = "password.txt";
const std::string TODO_FILE = "todo.txt";

// Helper functions for diary entries
std::vector<std::string> read_entries() {
    std::vector<std::string> entries;
    std::ifstream file(DIARY_FILE);
    if (!file)
        return entries;

    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty())
            entries.push_back(line);
    }
    return entries;
}

void save_entries(const std::vector<std::string>& entries) {
    std::ofstream file(DIARY_FILE, std::ios::trunc);
    for (const auto& entry : entries) {
        file << entry << "\n";
    }
}

// Helper functions for password persistence
std::string read_password() {
    std::ifstream file(PASSWORD_FILE);
    std::string pass;
    if (file) std::getline(file, pass);
    return pass.empty() ? "1234" : pass;  // Fallback default password if none saved
}

void save_password(const std::string& pass) {
    std::ofstream file(PASSWORD_FILE, std::ios::trunc);
    file << pass;
}

// Forward declarations
class DiaryMenuWindow;
class TodoListWindow;

// ---------------------- LoginWindow -------------------------
class LoginWindow : public Gtk::Window {
public:
    LoginWindow(const Glib::RefPtr<Gtk::Application>& app_);
    virtual ~LoginWindow() {}

private:
    Glib::RefPtr<Gtk::Application> app;
    Gtk::Box vbox{Gtk::Orientation::VERTICAL};
    Gtk::Entry password_entry;
    Gtk::Button login_button;
    Gtk::Button forgot_button;

    std::string correct_password;
    DiaryMenuWindow* diary_menu = nullptr;

    void show_message(const Glib::ustring& title, const Glib::ustring& message, Gtk::MessageType type);
    void on_login_clicked();
    void on_forgot_password_clicked();
};

// ---------------------- TodoListWindow -------------------------
class TodoListWindow : public Gtk::Window {
public:
    TodoListWindow();
    virtual ~TodoListWindow();

private:
    Gtk::Box vbox{Gtk::Orientation::VERTICAL, 6};
    Gtk::Box input_box{Gtk::Orientation::HORIZONTAL, 6};
    Gtk::Entry task_entry;
    Gtk::Button add_task_button{"Add Task"};
    Gtk::ScrolledWindow scrolled_window;
    Gtk::Box tasks_box{Gtk::Orientation::VERTICAL, 6};

    struct Task {
        Gtk::CheckButton* check_button;
        Gtk::Label* label;
        Gtk::Box* hbox;
    };
    // Use shared_ptr so toggling multiple items never invalidates pointers
    std::vector<std::shared_ptr<Task>> tasks;

    void on_add_task();
    void on_task_toggled(std::shared_ptr<Task> task);
    void load_tasks_from_file();
    void save_tasks_to_file();
};

// --------------------- DiaryMenuWindow ------------------------
class DiaryMenuWindow : public Gtk::Window {
public:
    DiaryMenuWindow();
    virtual ~DiaryMenuWindow() {}

private:
    Gtk::Box vbox{Gtk::Orientation::VERTICAL};

    Gtk::Button add_button{"Add Entry"};
    Gtk::Button view_button{"View Entries"};
    Gtk::Button edit_button{"Edit Entry"};
    Gtk::Button delete_button{"Delete Entry"};
    Gtk::Button todo_button{"Todo List"};

    std::string get_current_timestamp();
    void on_add();
    void on_view();
    void on_edit();
    void on_delete();
    void on_todo_list();

    TodoListWindow* todo_list_window = nullptr;
};

// ---------------- LoginWindow implementation -----------------

LoginWindow::LoginWindow(const Glib::RefPtr<Gtk::Application>& app_)
    : app(app_) {

    correct_password = read_password();

    set_title("Login");
    set_default_size(600, 400);
    set_resizable(false);
    set_hide_on_close(true);

    vbox.set_margin(20);
    vbox.set_spacing(20);

    // --- CSS (same color code as you had) ---
    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .main-window {
            background-color: #62a8dd;
        }
        .main-button {
            background-color: #4a6fa5;
            color: black;
            font-weight: bold;
            border-radius: 5px;
            padding: 10px;
        }
        .main-button:hover {
            background-color: #5a7fb5;
        }
        .main-entry {
            background-color: white;
            color: black;
            font-size: 16px;
            border-radius: 5px;
            padding: 8px;
        }
        label {
            color: black;
            font-size: 14px;
        }
    )");
    auto style_context = vbox.get_style_context();
    style_context->add_provider(css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    style_context->add_class("main-window");

    password_entry.set_visibility(false);
    password_entry.set_placeholder_text("Enter password");
    password_entry.set_size_request(300, 40);
    password_entry.get_style_context()->add_class("main-entry");

    login_button.set_label("Login");
    forgot_button.set_label("Forgot Password?");
    login_button.set_size_request(200, 50);
    forgot_button.set_size_request(200, 50);
    login_button.get_style_context()->add_class("main-button");
    forgot_button.get_style_context()->add_class("main-button");

    vbox.append(password_entry);
    vbox.append(login_button);
    vbox.append(forgot_button);

    set_child(vbox);

    login_button.signal_clicked().connect(sigc::mem_fun(*this, &LoginWindow::on_login_clicked));
    forgot_button.signal_clicked().connect(sigc::mem_fun(*this, &LoginWindow::on_forgot_password_clicked));
}

void LoginWindow::show_message(const Glib::ustring& title,
                              const Glib::ustring& message,
                              Gtk::MessageType type) {
    auto dialog = new Gtk::MessageDialog(*this, message, false, type, Gtk::ButtonsType::OK, true);
    dialog->set_title(title);
    dialog->set_modal(true);
    dialog->set_transient_for(*this);

    // Dialog CSS
    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .message-dialog {
            background-color: #62a8dd;
        }
        label {
            color: black;
        }
    )");
    dialog->get_content_area()->get_style_context()->add_provider(
        css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    dialog->get_content_area()->get_style_context()->add_class("message-dialog");

    dialog->signal_response().connect([dialog](int) {
        dialog->hide();
        delete dialog;
    });
    dialog->show();
}

void LoginWindow::on_login_clicked() {
    std::string entered = password_entry.get_text();
    if (entered == correct_password) {
        show_message("Login", "Login successful!", Gtk::MessageType::INFO);
        close();
        diary_menu = new DiaryMenuWindow();
        app->add_window(*diary_menu);
        diary_menu->show();
    } else {
        show_message("Login", "Incorrect password!", Gtk::MessageType::ERROR);
    }
}

void LoginWindow::on_forgot_password_clicked() {
    auto dialog = new Gtk::Dialog("Reset Password", *this);
    dialog->add_button("Cancel", Gtk::ResponseType::CANCEL);
    dialog->add_button("Reset", Gtk::ResponseType::OK);
    dialog->set_modal(true);
    dialog->set_transient_for(*this);
    dialog->set_default_size(400, 150);

    // Dialog CSS
    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .reset-dialog {
            background-color: #62a8dd;
        }
        label {
            color: black;
        }
    )");
    dialog->get_content_area()->get_style_context()->add_provider(
        css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    dialog->get_content_area()->get_style_context()->add_class("reset-dialog");

    auto content_area = dialog->get_content_area();
    auto new_password_entry = Gtk::make_managed<Gtk::Entry>();
    new_password_entry->set_visibility(false);
    new_password_entry->set_placeholder_text("Enter new password");
    new_password_entry->set_name("new-password-entry");

    auto entry_css = Gtk::CssProvider::create();
    entry_css->load_from_data(R"(
        #new-password-entry {
            color: black;
            background-color: white;
        }
    )");
    new_password_entry->get_style_context()->add_provider(
        entry_css, GTK_STYLE_PROVIDER_PRIORITY_USER);

    content_area->append(*new_password_entry);

    dialog->signal_response().connect([this, dialog, new_password_entry](int response_id) {
        if (response_id == Gtk::ResponseType::OK) {
            std::string new_pass = new_password_entry->get_text();
            if (new_pass.empty()) {
                show_message("Error", "Password cannot be empty!", Gtk::MessageType::ERROR);
            } else {
                correct_password = new_pass;
                save_password(correct_password);
                show_message("Success", "Password reset successfully!", Gtk::MessageType::INFO);
            }
        }
        dialog->close();
        delete dialog;
    });
    dialog->show();
}

// ---------------- TodoListWindow implementation ------------------

TodoListWindow::TodoListWindow() {
    set_title("Todo List");
    set_default_size(400, 300);

    // Window CSS (blue background)
    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .todo-window {
            background-color: #62a8dd;
        }
        .task-row {
            background-color: white;
            border-radius: 8px;
            padding: 8px;
        }
        entry {
            background-color: white;
            color: black;
            font-size: 16px;
            border-radius: 5px;
            padding: 6px;
        }
        button {
            background-color: #4a6fa5;
            color: black;
            font-weight: bold;
            border-radius: 5px;
            padding: 8px;
        }
        button:hover {
            background-color: #5a7fb5;
        }
    )");
    vbox.get_style_context()->add_provider(css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    vbox.get_style_context()->add_class("todo-window");

    // Input horizontal box (entry + add button)
    task_entry.set_placeholder_text("Enter new task");
    input_box.append(task_entry);
    input_box.append(add_task_button);

    add_task_button.signal_clicked().connect(sigc::mem_fun(*this, &TodoListWindow::on_add_task));

    // Tasks container inside scrolled window
    scrolled_window.set_child(tasks_box);
    scrolled_window.set_policy(Gtk::PolicyType::AUTOMATIC, Gtk::PolicyType::AUTOMATIC);
    scrolled_window.set_hexpand(true);
    scrolled_window.set_vexpand(true);

    // Add input and tasks container to main vertical box
    vbox.append(input_box);
    vbox.append(scrolled_window);

    set_child(vbox);

    load_tasks_from_file();
}

TodoListWindow::~TodoListWindow() {}

void TodoListWindow::on_add_task() {
    std::string task_text = task_entry.get_text();
    if (task_text.empty()) return;

    // Create container box for the checkbox and label
    auto hbox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 6);
    hbox->get_style_context()->add_class("task-row");

    auto check_button = Gtk::make_managed<Gtk::CheckButton>();
    auto label = Gtk::make_managed<Gtk::Label>(task_text);

    label->set_hexpand(true);
    label->set_halign(Gtk::Align::START);

    hbox->append(*check_button);
    hbox->append(*label);

    tasks_box.append(*hbox);

    auto new_task = std::make_shared<Task>(Task{check_button, label, hbox});
    tasks.push_back(new_task);

    // Connect checkbox toggled signal
    check_button->signal_toggled().connect([this, new_task]() {
        on_task_toggled(new_task);
    });

    task_entry.set_text(""); // clear entry
    task_entry.grab_focus();

    save_tasks_to_file();
    show();
}

void TodoListWindow::on_task_toggled(std::shared_ptr<Task> task) {
    if (task->check_button->get_active()) {
        // Mark as done if not already
        std::string text = task->label->get_text();
        if (text.find(" (done)") == std::string::npos) {
            task->label->set_text(text + " (done)");
        }
        // Move task to bottom
        tasks_box.remove(*task->hbox);
        tasks_box.append(*task->hbox);
    } else {
        // Undo done mark
        std::string text = task->label->get_text();
        size_t pos = text.find(" (done)");
        if (pos != std::string::npos) {
            task->label->set_text(text.substr(0, pos));
        }
    }
    save_tasks_to_file();
}

void TodoListWindow::load_tasks_from_file() {
    // Remove all children from tasks_box
    while (tasks_box.get_first_child()) {
        tasks_box.remove(*tasks_box.get_first_child());
    }
    tasks.clear();

    std::ifstream infile(TODO_FILE);
    std::string line;
    while (std::getline(infile, line)) {
        if (line.empty()) continue;

        bool checked = false;
        if (line.size() > 3 && line[0] == '[' && line[1] == 'x' && line[2] == ']') {
            checked = true;
            line = line.substr(4);  // Skip "[x] "
        } else if (line.size() > 3 && line[0] == '[' && line[1] == ' ' && line[2] == ']') {
            line = line.substr(4);  // Skip "[ ] "
        }

        auto hbox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 6);
        hbox->get_style_context()->add_class("task-row");

        auto check_button = Gtk::make_managed<Gtk::CheckButton>();
        auto label = Gtk::make_managed<Gtk::Label>(line);

        label->set_hexpand(true);
        label->set_halign(Gtk::Align::START);

        hbox->append(*check_button);
        hbox->append(*label);
        tasks_box.append(*hbox);

        auto new_task = std::make_shared<Task>(Task{check_button, label, hbox});
        tasks.push_back(new_task);

        check_button->set_active(checked);
        if (checked && label->get_text().find(" (done)") == std::string::npos)
            label->set_text(label->get_text() + " (done)");

        check_button->signal_toggled().connect([this, new_task]() {
            on_task_toggled(new_task);
        });
    }
    show();
}

void TodoListWindow::save_tasks_to_file() {
    std::ofstream outfile(TODO_FILE, std::ios::trunc);
    for (const auto& task : tasks) {
        std::string prefix = task->check_button->get_active() ? "[x] " : "[ ] ";
        std::string text = task->label->get_text();
        // Remove " (done)" from text before saving if exists
        size_t pos = text.find(" (done)");
        if (pos != std::string::npos)
            text = text.substr(0, pos);
        outfile << prefix << text << "\n";
    }
    outfile.close();
}

// ---------------- DiaryMenuWindow implementation -----------------

std::string DiaryMenuWindow::get_current_timestamp() {
    std::time_t now = std::time(nullptr);
    std::tm tm = *std::localtime(&now);
    std::ostringstream time_stream;
    time_stream << std::put_time(&tm, "[%Y-%m-%d %H:%M:%S]");
    return time_stream.str();
}

DiaryMenuWindow::DiaryMenuWindow() {
    set_title("Diary Menu");
    set_default_size(600, 400);
    set_hide_on_close(true);

    vbox.set_margin(20);
    vbox.set_spacing(20);

    // Window CSS (same palette as before)
    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .main-window {
            background-color: #5e9ecf;
        }
        #add-button, #view-button, #edit-button, #delete-button, #todo-button {
            background-color: #4a6fa5;
            color: black;
            font-weight: bold;
            border-radius: 5px;
            padding: 10px;
            font-size: 16px;
        }
        #add-button:hover, #view-button:hover, #edit-button:hover, #delete-button:hover, #todo-button:hover {
            background-color: #5a7fb5;
        }
        .view-text-container, .text-container {
            background-color: white;
            color: black;
            border-radius: 8px;
            padding: 8px;
        }
        textview, entry, combobox {
            background-color: white;
            color: black;
        }
        scrolledwindow {
            background-color: white;
            border-radius: 5px;
        }
        label {
            color: black;
        }
    )");

    auto style_context = vbox.get_style_context();
    style_context->add_provider(css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    style_context->add_class("main-window");

    add_button.set_size_request(200, 50);
    view_button.set_size_request(200, 50);
    edit_button.set_size_request(200, 50);
    delete_button.set_size_request(200, 50);
    todo_button.set_size_request(200, 50);

    vbox.append(add_button);
    vbox.append(view_button);
    vbox.append(edit_button);
    vbox.append(delete_button);
    vbox.append(todo_button);

    add_button.set_name("add-button");
    view_button.set_name("view-button");
    edit_button.set_name("edit-button");
    delete_button.set_name("delete-button");
    todo_button.set_name("todo-button");

    set_child(vbox);

    add_button.signal_clicked().connect(sigc::mem_fun(*this, &DiaryMenuWindow::on_add));
    view_button.signal_clicked().connect(sigc::mem_fun(*this, &DiaryMenuWindow::on_view));
    edit_button.signal_clicked().connect(sigc::mem_fun(*this, &DiaryMenuWindow::on_edit));
    delete_button.signal_clicked().connect(sigc::mem_fun(*this, &DiaryMenuWindow::on_delete));
    todo_button.signal_clicked().connect(sigc::mem_fun(*this, &DiaryMenuWindow::on_todo_list));
}

void DiaryMenuWindow::on_add() {
    auto dialog = new Gtk::Dialog("Add Entry", *this);
    dialog->add_button("Cancel", Gtk::ResponseType::CANCEL);
    dialog->add_button("Save", Gtk::ResponseType::OK);
    dialog->set_modal(true);
    dialog->set_transient_for(*this);
    dialog->set_default_size(600, 400);

    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .add-dialog {
            background-color: #62a8dd;
        }
        textview {
            color: black;
            background-color: white;
        }
        scrolledwindow {
            background-color: white;
        }
    )");
    dialog->get_content_area()->get_style_context()->add_provider(
        css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    dialog->get_content_area()->get_style_context()->add_class("add-dialog");

    auto content_area = dialog->get_content_area();
    auto box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
    box->set_margin(16);
    box->set_hexpand(true);
    box->set_vexpand(true);

    auto scrolled_window = Gtk::make_managed<Gtk::ScrolledWindow>();
    scrolled_window->set_policy(Gtk::PolicyType::AUTOMATIC, Gtk::PolicyType::AUTOMATIC);
    scrolled_window->set_min_content_height(300);
    scrolled_window->set_min_content_width(500);

    auto textview = Gtk::make_managed<Gtk::TextView>();
    textview->set_wrap_mode(Gtk::WrapMode::WORD_CHAR);
    textview->set_name("entry-textview");

    auto textview_css = Gtk::CssProvider::create();
    textview_css->load_from_data(R"(
        #entry-textview {
            color: black;
            background-color: white;
            font-size: 16px;
            padding: 10px;
        }
    )");
    textview->get_style_context()->add_provider(
        textview_css, GTK_STYLE_PROVIDER_PRIORITY_USER);

    scrolled_window->set_child(*textview);
    box->append(*scrolled_window);
    content_area->append(*box);

    dialog->signal_response().connect([this, dialog, textview](int response_id) {
        if (response_id == Gtk::ResponseType::OK) {
            auto buffer = textview->get_buffer();
            std::string entry_content = buffer->get_text();
            if (!entry_content.empty()) {
                std::string timestamped_entry = get_current_timestamp() + " " + entry_content;
                std::ofstream file(DIARY_FILE, std::ios::app);
                file << timestamped_entry << "\n";
            }
        }
        dialog->close();
        delete dialog;
    });
    dialog->show();
}

void DiaryMenuWindow::on_view() {
    auto dialog = new Gtk::Dialog("View Entries", *this);
    dialog->add_button("Close", Gtk::ResponseType::CLOSE);
    dialog->set_modal(true);
    dialog->set_transient_for(*this);
    dialog->set_default_size(600, 400);

    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .view-dialog {
            background-color: #62a8dd;
        }
        textview, .view-text-container {
            background-color: white;
            color: black;
        }
        scrolledwindow {
            background-color: white;
            border-radius: 5px;
        }
    )");
    dialog->get_content_area()->get_style_context()->add_provider(
        css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    dialog->get_content_area()->get_style_context()->add_class("view-dialog");

    auto content_area = dialog->get_content_area();
    auto container = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
    container->get_style_context()->add_class("view-text-container");
    container->set_margin(10);
    container->set_hexpand(true);
    container->set_vexpand(true);

    auto scrolled_window = Gtk::make_managed<Gtk::ScrolledWindow>();
    scrolled_window->set_policy(Gtk::PolicyType::AUTOMATIC, Gtk::PolicyType::AUTOMATIC);
    scrolled_window->set_hexpand(true);
    scrolled_window->set_vexpand(true);

    auto textview = Gtk::make_managed<Gtk::TextView>();
    textview->set_editable(false);
    textview->set_wrap_mode(Gtk::WrapMode::WORD_CHAR);
    textview->set_name("view-textview");

    auto textview_css = Gtk::CssProvider::create();
    textview_css->load_from_data(R"(
        #view-textview {
            color: black;
            background-color: white;
            font-size: 16px;
            padding: 10px;
        }
    )");
    textview->get_style_context()->add_provider(
        textview_css, GTK_STYLE_PROVIDER_PRIORITY_USER);

    scrolled_window->set_child(*textview);
    container->append(*scrolled_window);
    content_area->append(*container);

    auto buffer = textview->get_buffer();
    std::stringstream ss;
    auto entries = read_entries();
    for (size_t i = 0; i < entries.size(); ++i) {
        size_t timestamp_end = entries[i].find("] ");
        if (timestamp_end != std::string::npos) {
            ss << (i + 1) << ". " << entries[i].substr(0, timestamp_end + 1) << "\n";
            ss << "   " << entries[i].substr(timestamp_end + 2) << "\n\n";
        } else {
            ss << (i + 1) << ". " << entries[i] << "\n\n";
        }
    }
    buffer->set_text(ss.str());

    dialog->signal_response().connect([dialog](int) {
        dialog->close();
        delete dialog;
    });
    dialog->show();
}

void DiaryMenuWindow::on_edit() {
    auto entries = read_entries();
    if (entries.empty()) {
        auto msg = new Gtk::MessageDialog(*this, "No entries to edit", false, Gtk::MessageType::INFO);
        msg->set_modal(true);
        msg->set_transient_for(*this);
        msg->signal_response().connect([msg](int) { delete msg; });
        msg->show();
        return;
    }

    // Create selection dialog
    auto select_dialog = new Gtk::Dialog("Select Entry to Edit", *this);
    select_dialog->add_button("Cancel", Gtk::ResponseType::CANCEL);
    select_dialog->add_button("Edit", Gtk::ResponseType::OK);
    select_dialog->set_default_size(400, 200);

    // Dialog CSS
    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .select-dialog {
            background-color: #62a8dd;
        }
        combobox {
            color: black;
            background-color: white;
        }
    )");
    select_dialog->get_content_area()->get_style_context()->add_provider(
        css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    select_dialog->get_content_area()->get_style_context()->add_class("select-dialog");

    // Add combo box for entry selection
    auto combo = Gtk::make_managed<Gtk::ComboBoxText>();
    for (size_t i = 0; i < entries.size(); ++i) {
        std::string preview = entries[i].substr(0, 30);
        if (entries[i].size() > 30)
            preview += "...";
        combo->append(std::to_string(i + 1) + ": " + preview);
    }
    combo->set_active(0);

    select_dialog->get_content_area()->append(*combo);

    // Show selection dialog and wait for response
    select_dialog->signal_response().connect([this, select_dialog, combo, entries](int response_id) {
        if (response_id == Gtk::ResponseType::OK) {
            int index = combo->get_active_row_number();
            std::string selected_entry = entries[index];

            // Extract timestamp and content
            size_t timestamp_end = selected_entry.find("] ");
            std::string timestamp = (timestamp_end != std::string::npos) ?
                selected_entry.substr(0, timestamp_end + 1) : "";
            std::string content = (timestamp_end != std::string::npos) ?
                selected_entry.substr(timestamp_end + 2) : selected_entry;

            // Create edit dialog
            auto edit_dialog = new Gtk::Dialog("Edit Entry", *this);
            edit_dialog->add_button("Cancel", Gtk::ResponseType::CANCEL);
            edit_dialog->add_button("Save", Gtk::ResponseType::OK);
            edit_dialog->set_default_size(600, 400);

            // CSS for edit dialog
            auto css_provider2 = Gtk::CssProvider::create();
            css_provider2->load_from_data(R"(
                .edit-dialog {
                    background-color: #62a8dd;
                }
                textview {
                    color: black;
                    background-color: white;
                }
                scrolledwindow {
                    background-color: white;
                }
            )");
            edit_dialog->get_content_area()->get_style_context()->add_provider(
                css_provider2, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
            edit_dialog->get_content_area()->get_style_context()->add_class("edit-dialog");

            // Add text view for editing
            auto scrolled_window = Gtk::make_managed<Gtk::ScrolledWindow>();
            auto textview = Gtk::make_managed<Gtk::TextView>();
            textview->get_buffer()->set_text(content);
            textview->set_wrap_mode(Gtk::WrapMode::WORD_CHAR);
            textview->set_editable(true);
            scrolled_window->set_child(*textview);
            edit_dialog->get_content_area()->append(*scrolled_window);

            // Grab focus on textview once dialog is shown
            edit_dialog->signal_show().connect([textview]() {
                textview->grab_focus();
            });

            // Handle edit dialog response
            edit_dialog->signal_response().connect([this, edit_dialog, textview, index, entries, timestamp](int response_id) {
                if (response_id == Gtk::ResponseType::OK) {
                    auto buffer = textview->get_buffer();
                    std::string edited_content = buffer->get_text();
                    if (!edited_content.empty()) {
                        auto all_entries = entries;
                        all_entries[index] = timestamp + " " + edited_content;
                        save_entries(all_entries);
                    }
                }
                delete edit_dialog;
            });

            edit_dialog->show();
        }
        delete select_dialog;
    });

    select_dialog->show();
}

void DiaryMenuWindow::on_delete() {
    auto entries = read_entries();
    if (entries.empty()) {
        auto msg = new Gtk::MessageDialog(*this, "No entries to delete", false, Gtk::MessageType::INFO);
        msg->set_modal(true);
        msg->set_transient_for(*this);

        auto css_provider = Gtk::CssProvider::create();
        css_provider->load_from_data(R"(
            .message-dialog {
                background-color: #62a8dd;
            }
            label {
                color: black;
            }
        )");
        msg->get_content_area()->get_style_context()->add_provider(
            css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        msg->get_content_area()->get_style_context()->add_class("message-dialog");

        msg->signal_response().connect([msg](int) {
            msg->close();
            delete msg;
        });
        msg->show();
        return;
    }

    auto select_dialog = new Gtk::Dialog("Select Entry to Delete", *this);
    select_dialog->add_button("Cancel", Gtk::ResponseType::CANCEL);
    select_dialog->add_button("Delete", Gtk::ResponseType::OK);
    select_dialog->set_modal(true);
    select_dialog->set_transient_for(*this);
    select_dialog->set_default_size(600, 400);

    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        .delete-dialog {
            background-color: #62a8dd;
        }
        combobox {
            color: black;
            background-color: white;
        }
    )");
    select_dialog->get_content_area()->get_style_context()->add_provider(
        css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    select_dialog->get_content_area()->get_style_context()->add_class("delete-dialog");

    auto content_area = select_dialog->get_content_area();
    auto combo = Gtk::make_managed<Gtk::ComboBoxText>();
    combo->set_name("delete-combo");

    auto combo_css = Gtk::CssProvider::create();
    combo_css->load_from_data(R"(
        #delete-combo {
            color: black;
            background-color: white;
        }
    )");
    combo->get_style_context()->add_provider(
        combo_css, GTK_STYLE_PROVIDER_PRIORITY_USER);

    for (size_t i = 0; i < entries.size(); ++i) {
        std::string preview = entries[i].substr(0, 30);
        if (entries[i].size() > 30)
            preview += "...";
        combo->append(std::to_string(i + 1) + ": " + preview);
    }
    combo->set_active(0);
    content_area->append(*combo);

    select_dialog->signal_response().connect([select_dialog, combo, entries](int response_id) mutable {
        if (response_id != Gtk::ResponseType::OK) {
            select_dialog->close();
            delete select_dialog;
            return;
        }
        int index = combo->get_active_row_number();
        std::vector<std::string> all_entries = entries;
        all_entries.erase(all_entries.begin() + index);
        save_entries(all_entries);

        select_dialog->close();
        delete select_dialog;
    });
    select_dialog->show();
}

void DiaryMenuWindow::on_todo_list() {
    if (!todo_list_window) {
        todo_list_window = new TodoListWindow();
        todo_list_window->set_transient_for(*this);
    }
    todo_list_window->show();
    todo_list_window->present();
}

// --------------------------- main -----------------------------

int main(int argc, char* argv[]) {
    auto app = Gtk::Application::create("org.gtkmm.loginapp");

    // Global CSS (same palette you had)
    auto css_provider = Gtk::CssProvider::create();
    css_provider->load_from_data(R"(
        window {
            background-color: #62a8dd;
        }
        button {
            background-color: #4a6fa5;
            color: black;
            font-weight: bold;
            border-radius: 5px;
            padding: 10px;
        }
        button:hover {
            background-color: #5a7fb5;
        }
        entry {
            background-color: white;
            color: black;
            font-size: 16px;
            border-radius: 5px;
            padding: 8px;
        }
        label {
            color: black;
        }
        textview, .text-container {
            color: black;
            background-color: white;
        }
        scrolledwindow {
            background-color: white;
            border-radius: 5px;
        }
        combobox {
            color: black;
            background-color: white;
        }
    )");

    auto display = Gdk::Display::get_default();
    Gtk::StyleContext::add_provider_for_display(display, css_provider, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    return app->make_window_and_run<LoginWindow>(argc, argv, app);
}

// checklist_generator.cpp
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <random>
#include <ctime>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <getopt.h>

using namespace std;
using json = nlohmann::json;

struct Item {
    string description;
    string priority;
    string category;
    string notes;
    bool completed = false;
};

struct Template {
    string name;
    string description;
    vector<Item> items;
};

struct Checklist {
    string id;
    string template_name;
    vector<Item> items;
    string created_at;
};

class App {
private:
    vector<Template> templates;
    vector<Checklist> checklists;
    string templatesFile = "templates.json";
    string checklistsFile = "checklists.json";

    string generateId() {
        static const char* hex = "0123456789abcdef";
        string id;
        for (int i = 0; i < 8; i++) id += hex[rand() % 16];
        return id;
    }

    void load() {
        ifstream f(templatesFile);
        if (f.is_open()) {
            json j;
            f >> j;
            for (auto& item : j) {
                Template t;
                t.name = item["name"];
                t.description = item["description"];
                for (auto& i : item["items"]) {
                    Item it;
                    it.description = i["description"];
                    it.priority = i["priority"];
                    it.category = i["category"];
                    it.notes = i["notes"];
                    it.completed = i["completed"];
                    t.items.push_back(it);
                }
                templates.push_back(t);
            }
        }
        f.close();
        ifstream f2(checklistsFile);
        if (f2.is_open()) {
            json j;
            f2 >> j;
            for (auto& item : j) {
                Checklist c;
                c.id = item["id"];
                c.template_name = item["template_name"];
                for (auto& i : item["items"]) {
                    Item it;
                    it.description = i["description"];
                    it.priority = i["priority"];
                    it.category = i["category"];
                    it.notes = i["notes"];
                    it.completed = i["completed"];
                    c.items.push_back(it);
                }
                c.created_at = item["created_at"];
                checklists.push_back(c);
            }
        }
    }

    void save() {
        json j = json::array();
        for (auto& t : templates) {
            json items = json::array();
            for (auto& i : t.items) {
                items.push_back({{"description", i.description}, {"priority", i.priority}, {"category", i.category}, {"notes", i.notes}, {"completed", i.completed}});
            }
            j.push_back({{"name", t.name}, {"description", t.description}, {"items", items}});
        }
        ofstream f(templatesFile);
        f << setw(2) << j << endl;
        f.close();

        json j2 = json::array();
        for (auto& c : checklists) {
            json items = json::array();
            for (auto& i : c.items) {
                items.push_back({{"description", i.description}, {"priority", i.priority}, {"category", i.category}, {"notes", i.notes}, {"completed", i.completed}});
            }
            j2.push_back({{"id", c.id}, {"template_name", c.template_name}, {"items", items}, {"created_at", c.created_at}});
        }
        ofstream f2(checklistsFile);
        f2 << setw(2) << j2 << endl;
    }

    Template* getTemplate(const string& name) {
        for (auto& t : templates) if (t.name == name) return &t;
        return nullptr;
    }

    Checklist* getChecklist(const string& id) {
        for (auto& c : checklists) if (c.id == id) return &c;
        return nullptr;
    }

public:
    App() { srand(time(nullptr)); load(); }

    void templateCreate(const string& name, const string& description) {
        if (getTemplate(name)) {
            cout << "Template '" << name << "' already exists.\n";
            return;
        }
        Template t; t.name = name; t.description = description;
        templates.push_back(t);
        save();
        cout << "✅ Template '" << name << "' created.\n";
    }

    void templateAddItem(const string& name, const string& desc, const string& priority, const string& category, const string& notes) {
        Template* t = getTemplate(name);
        if (!t) {
            cout << "Template '" << name << "' not found.\n";
            return;
        }
        Item it; it.description = desc; it.priority = priority; it.category = category; it.notes = notes;
        t->items.push_back(it);
        save();
        cout << "✅ Item added to '" << name << "'.\n";
    }

    void templateList() {
        if (templates.empty()) {
            cout << "No templates.\n";
            return;
        }
        cout << "\n📋 Templates:\n";
        for (auto& t : templates) {
            cout << "  " << t.name << " – " << t.items.size() << " items\n";
        }
    }

    void templateShow(const string& name) {
        Template* t = getTemplate(name);
        if (!t) {
            cout << "Template '" << name << "' not found.\n";
            return;
        }
        cout << "\n📋 Template: " << t->name << "\n";
        if (!t->description.empty()) cout << "Description: " << t->description << "\n";
        cout << "Items:\n";
        for (size_t i = 0; i < t->items.size(); i++) {
            auto& it = t->items[i];
            cout << "  " << i+1 << ". [" << it.priority << "] " << it.description;
            if (!it.category.empty()) cout << " (" << it.category << ")";
            cout << "\n";
        }
    }

    void checklistGenerate(const string& templateName, const string& output) {
        Template* t = getTemplate(templateName);
        if (!t) {
            cout << "Template '" << templateName << "' not found.\n";
            return;
        }
        Checklist c;
        c.id = generateId();
        c.template_name = templateName;
        for (auto& it : t->items) {
            Item i;
            i.description = it.description;
            i.priority = it.priority;
            i.category = it.category;
            i.notes = it.notes;
            i.completed = false;
            c.items.push_back(i);
        }
        c.created_at = "2026-08-21T12:00:00Z"; // simplified
        checklists.push_back(c);
        save();
        cout << "✅ Checklist generated (ID: " << c.id << ")\n";
        if (!output.empty()) {
            json j = {{"id", c.id}, {"template_name", c.template_name}, {"items", {}}, {"created_at", c.created_at}};
            for (auto& i : c.items) {
                j["items"].push_back({{"description", i.description}, {"priority", i.priority}, {"category", i.category}, {"notes", i.notes}, {"completed", i.completed}});
            }
            ofstream f(output);
            f << setw(2) << j << endl;
            cout << "   Exported to " << output << "\n";
        }
    }

    void checklistList() {
        if (checklists.empty()) {
            cout << "No checklists.\n";
            return;
        }
        cout << "\n📋 Checklists:\n";
        for (auto& c : checklists) {
            int done = 0;
            for (auto& i : c.items) if (i.completed) done++;
            cout << "  " << c.id << " – " << c.template_name << " (" << done << "/" << c.items.size() << ")\n";
        }
    }

    void checklistShow(const string& id) {
        Checklist* c = getChecklist(id);
        if (!c) {
            cout << "Checklist '" << id << "' not found.\n";
            return;
        }
        int done = 0;
        for (auto& i : c->items) if (i.completed) done++;
        double pct = c->items.empty() ? 0 : (double)done / c->items.size() * 100;
        cout << "\n📋 Checklist (ID: " << c->id << ")\n";
        cout << "Template: " << c->template_name << "\n";
        cout << "Progress: " << done << "/" << c->items.size() << " (" << pct << "%)\n";
        for (size_t i = 0; i < c->items.size(); i++) {
            auto& it = c->items[i];
            string status = it.completed ? "[X]" : "[ ]";
            cout << "  " << i+1 << ". " << status << " " << it.description;
            if (!it.category.empty()) cout << " (" << it.category << ")";
            cout << "\n";
        }
    }

    void checklistCheck(const string& id, int index) {
        Checklist* c = getChecklist(id);
        if (!c) {
            cout << "Checklist '" << id << "' not found.\n";
            return;
        }
        if (index < 1 || index > (int)c->items.size()) {
            cout << "Invalid index. Must be 1.." << c->items.size() << "\n";
            return;
        }
        auto& item = c->items[index-1];
        if (item.completed) {
            cout << "Item " << index << " already completed.\n";
        } else {
            item.completed = true;
            save();
            cout << "✅ Item " << index << " marked as completed.\n";
        }
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: checklist_generator <command> [options]\n";
        return 1;
    }
    App app;
    string cmd = argv[1];

    if (cmd == "template") {
        if (argc < 3) { cerr << "template: create, add-item, list, show\n"; return 1; }
        string sub = argv[2];
        if (sub == "create") {
            if (argc < 4) { cerr << "template create <name> [--description <desc>]\n"; return 1; }
            string name = argv[3];
            string desc = "";
            for (int i=4; i<argc; i++) {
                if (string(argv[i]) == "--description" && i+1 < argc) {
                    desc = argv[++i];
                }
            }
            app.templateCreate(name, desc);
        } else if (sub == "add-item") {
            if (argc < 5) { cerr << "template add-item <template_name> <description> [--priority <p>] [--category <c>] [--notes <n>]\n"; return 1; }
            string name = argv[3];
            string desc = argv[4];
            string priority = "medium", category = "", notes = "";
            for (int i=5; i<argc; i++) {
                if (string(argv[i]) == "--priority" && i+1 < argc) priority = argv[++i];
                if (string(argv[i]) == "--category" && i+1 < argc) category = argv[++i];
                if (string(argv[i]) == "--notes" && i+1 < argc) notes = argv[++i];
            }
            app.templateAddItem(name, desc, priority, category, notes);
        } else if (sub == "list") {
            app.templateList();
        } else if (sub == "show") {
            if (argc < 4) { cerr << "template show <name>\n"; return 1; }
            app.templateShow(argv[3]);
        } else {
            cerr << "Unknown template subcommand\n";
        }
    } else if (cmd == "checklist") {
        if (argc < 3) { cerr << "checklist: generate, list, show, check\n"; return 1; }
        string sub = argv[2];
        if (sub == "generate") {
            if (argc < 4) { cerr << "checklist generate <template_name> [--output <file>]\n"; return 1; }
            string tmpl = argv[3];
            string out = "";
            for (int i=4; i<argc; i++) {
                if (string(argv[i]) == "--output" && i+1 < argc) {
                    out = argv[++i];
                }
            }
            app.checklistGenerate(tmpl, out);
        } else if (sub == "list") {
            app.checklistList();
        } else if (sub == "show") {
            if (argc < 4) { cerr << "checklist show <checklist_id>\n"; return 1; }
            app.checklistShow(argv[3]);
        } else if (sub == "check") {
            if (argc < 5) { cerr << "checklist check <checklist_id> <index>\n"; return 1; }
            app.checklistCheck(argv[3], stoi(argv[4]));
        } else {
            cerr << "Unknown checklist subcommand\n";
        }
    } else {
        cerr << "Unknown command. Use template or checklist.\n";
        return 1;
    }
    return 0;
}

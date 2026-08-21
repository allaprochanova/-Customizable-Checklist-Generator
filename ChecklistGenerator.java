// ChecklistGenerator.java
import java.io.*;
import java.nio.file.*;
import java.time.*;
import java.util.*;
import com.google.gson.*;

class Item {
    String description;
    String priority;
    String category;
    String notes;
    boolean completed;

    public Item() {}
    public Item(String description, String priority, String category, String notes) {
        this.description = description;
        this.priority = priority;
        this.category = category;
        this.notes = notes;
        this.completed = false;
    }
}

class Template {
    String name;
    String description;
    List<Item> items = new ArrayList<>();
}

class Checklist {
    String id;
    String template_name;
    List<Item> items = new ArrayList<>();
    String created_at;

    public Checklist() {}
    public Checklist(String template_name, List<Item> items, String id) {
        this.id = id;
        this.template_name = template_name;
        this.items = items;
        this.created_at = Instant.now().toString();
    }
}

public class ChecklistGenerator {
    private List<Template> templates = new ArrayList<>();
    private List<Checklist> checklists = new ArrayList<>();
    private final String templatesFile = "templates.json";
    private final String checklistsFile = "checklists.json";
    private final Gson gson = new GsonBuilder().setPrettyPrinting().create();

    public ChecklistGenerator() {
        load();
    }

    private void load() {
        try {
            Path path = Paths.get(templatesFile);
            if (Files.exists(path)) {
                String json = new String(Files.readAllBytes(path));
                Template[] arr = gson.fromJson(json, Template[].class);
                templates = Arrays.asList(arr);
            }
            path = Paths.get(checklistsFile);
            if (Files.exists(path)) {
                String json = new String(Files.readAllBytes(path));
                Checklist[] arr = gson.fromJson(json, Checklist[].class);
                checklists = Arrays.asList(arr);
            }
        } catch (Exception e) {}
    }

    private void save() {
        try {
            Files.write(Paths.get(templatesFile), gson.toJson(templates).getBytes());
            Files.write(Paths.get(checklistsFile), gson.toJson(checklists).getBytes());
        } catch (Exception e) {}
    }

    private Template getTemplate(String name) {
        for (Template t : templates) if (t.name.equals(name)) return t;
        return null;
    }

    private Checklist getChecklist(String id) {
        for (Checklist c : checklists) if (c.id.equals(id)) return c;
        return null;
    }

    public void templateCreate(String name, String description) {
        if (getTemplate(name) != null) {
            System.out.printf("Template '%s' already exists.\n", name);
            return;
        }
        Template t = new Template();
        t.name = name;
        t.description = description;
        templates.add(t);
        save();
        System.out.printf("✅ Template '%s' created.\n", name);
    }

    public void templateAddItem(String name, String desc, String priority, String category, String notes) {
        Template t = getTemplate(name);
        if (t == null) {
            System.out.printf("Template '%s' not found.\n", name);
            return;
        }
        Item item = new Item(desc, priority, category, notes);
        t.items.add(item);
        save();
        System.out.printf("✅ Item added to '%s'.\n", name);
    }

    public void templateList() {
        if (templates.isEmpty()) {
            System.out.println("No templates.");
            return;
        }
        System.out.println("\n📋 Templates:");
        for (Template t : templates) {
            System.out.printf("  %s – %d items\n", t.name, t.items.size());
        }
    }

    public void templateShow(String name) {
        Template t = getTemplate(name);
        if (t == null) {
            System.out.printf("Template '%s' not found.\n", name);
            return;
        }
        System.out.printf("\n📋 Template: %s\n", t.name);
        if (!t.description.isEmpty()) System.out.printf("Description: %s\n", t.description);
        System.out.println("Items:");
        for (int i = 0; i < t.items.size(); i++) {
            Item item = t.items.get(i);
            System.out.printf("  %d. [%s] %s", i+1, item.priority, item.description);
            if (!item.category.isEmpty()) System.out.printf(" (%s)", item.category);
            System.out.println();
        }
    }

    public void checklistGenerate(String templateName, String output) {
        Template t = getTemplate(templateName);
        if (t == null) {
            System.out.printf("Template '%s' not found.\n", templateName);
            return;
        }
        List<Item> items = new ArrayList<>();
        for (Item it : t.items) {
            items.add(new Item(it.description, it.priority, it.category, it.notes));
        }
        String id = UUID.randomUUID().toString().substring(0,8);
        Checklist c = new Checklist(templateName, items, id);
        checklists.add(c);
        save();
        System.out.printf("✅ Checklist generated (ID: %s)\n", c.id);
        if (output != null) {
            try {
                Files.write(Paths.get(output), gson.toJson(c).getBytes());
                System.out.printf("   Exported to %s\n", output);
            } catch (Exception e) {}
        }
    }

    public void checklistList() {
        if (checklists.isEmpty()) {
            System.out.println("No checklists.");
            return;
        }
        System.out.println("\n📋 Checklists:");
        for (Checklist c : checklists) {
            long done = c.items.stream().filter(i -> i.completed).count();
            System.out.printf("  %s – %s (%d/%d)\n", c.id, c.template_name, done, c.items.size());
        }
    }

    public void checklistShow(String id) {
        Checklist c = getChecklist(id);
        if (c == null) {
            System.out.printf("Checklist '%s' not found.\n", id);
            return;
        }
        long done = c.items.stream().filter(i -> i.completed).count();
        double pct = c.items.isEmpty() ? 0 : (double) done / c.items.size() * 100;
        System.out.printf("\n📋 Checklist (ID: %s)\n", c.id);
        System.out.printf("Template: %s\n", c.template_name);
        System.out.printf("Progress: %d/%d (%.1f%%)\n", done, c.items.size(), pct);
        for (int i = 0; i < c.items.size(); i++) {
            Item item = c.items.get(i);
            String status = item.completed ? "[X]" : "[ ]";
            System.out.printf("  %d. %s %s", i+1, status, item.description);
            if (!item.category.isEmpty()) System.out.printf(" (%s)", item.category);
            System.out.println();
        }
    }

    public void checklistCheck(String id, int index) {
        Checklist c = getChecklist(id);
        if (c == null) {
            System.out.printf("Checklist '%s' not found.\n", id);
            return;
        }
        if (index < 1 || index > c.items.size()) {
            System.out.printf("Invalid index. Must be 1..%d\n", c.items.size());
            return;
        }
        Item item = c.items.get(index-1);
        if (item.completed) {
            System.out.printf("Item %d already completed.\n", index);
        } else {
            item.completed = true;
            save();
            System.out.printf("✅ Item %d marked as completed.\n", index);
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length < 1) {
            System.out.println("Usage: ChecklistGenerator <command> [options]");
            return;
        }
        ChecklistGenerator app = new ChecklistGenerator();
        String cmd = args[0];
        switch (cmd) {
            case "template":
                if (args.length < 2) { System.out.println("template: create, add-item, list, show"); return; }
                String sub = args[1];
                switch (sub) {
                    case "create":
                        if (args.length < 3) { System.out.println("template create <name> [--description <desc>]"); return; }
                        String name = args[2];
                        String desc = "";
                        for (int i=3; i<args.length; i++) {
                            if (args[i].equals("--description") && i+1 < args.length) {
                                desc = args[++i];
                            }
                        }
                        app.templateCreate(name, desc);
                        break;
                    case "add-item":
                        if (args.length < 4) { System.out.println("template add-item <template_name> <description> [--priority <p>] [--category <c>] [--notes <n>]"); return; }
                        String tname = args[2];
                        String tdesc = args[3];
                        String priority = "medium";
                        String category = "";
                        String notes = "";
                        for (int i=4; i<args.length; i++) {
                            if (args[i].equals("--priority") && i+1 < args.length) priority = args[++i];
                            if (args[i].equals("--category") && i+1 < args.length) category = args[++i];
                            if (args[i].equals("--notes") && i+1 < args.length) notes = args[++i];
                        }
                        app.templateAddItem(tname, tdesc, priority, category, notes);
                        break;
                    case "list":
                        app.templateList();
                        break;
                    case "show":
                        if (args.length < 3) { System.out.println("template show <name>"); return; }
                        app.templateShow(args[2]);
                        break;
                    default:
                        System.out.println("Unknown template subcommand");
                }
                break;
            case "checklist":
                if (args.length < 2) { System.out.println("checklist: generate, list, show, check"); return; }
                String csub = args[1];
                switch (csub) {
                    case "generate":
                        if (args.length < 3) { System.out.println("checklist generate <template_name> [--output <file>]"); return; }
                        String tmpl = args[2];
                        String out = null;
                        for (int i=3; i<args.length; i++) {
                            if (args[i].equals("--output") && i+1 < args.length) {
                                out = args[++i];
                            }
                        }
                        app.checklistGenerate(tmpl, out);
                        break;
                    case "list":
                        app.checklistList();
                        break;
                    case "show":
                        if (args.length < 3) { System.out.println("checklist show <checklist_id>"); return; }
                        app.checklistShow(args[2]);
                        break;
                    case "check":
                        if (args.length < 4) { System.out.println("checklist check <checklist_id> <index>"); return; }
                        app.checklistCheck(args[2], Integer.parseInt(args[3]));
                        break;
                    default:
                        System.out.println("Unknown checklist subcommand");
                }
                break;
            default:
                System.out.println("Unknown command. Use template or checklist.");
        }
    }
}

// ChecklistGenerator.cs
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Serialization;

class Item
{
    [JsonPropertyName("description")]
    public string Description { get; set; }
    [JsonPropertyName("priority")]
    public string Priority { get; set; } = "medium";
    [JsonPropertyName("category")]
    public string Category { get; set; } = "";
    [JsonPropertyName("notes")]
    public string Notes { get; set; } = "";
    [JsonPropertyName("completed")]
    public bool Completed { get; set; } = false;
}

class Template
{
    [JsonPropertyName("name")]
    public string Name { get; set; }
    [JsonPropertyName("description")]
    public string Description { get; set; } = "";
    [JsonPropertyName("items")]
    public List<Item> Items { get; set; } = new List<Item>();
}

class Checklist
{
    [JsonPropertyName("id")]
    public string Id { get; set; }
    [JsonPropertyName("template_name")]
    public string TemplateName { get; set; }
    [JsonPropertyName("items")]
    public List<Item> Items { get; set; } = new List<Item>();
    [JsonPropertyName("created_at")]
    public string CreatedAt { get; set; } = DateTime.Now.ToString("o");
}

class App
{
    private List<Template> templates = new List<Template>();
    private List<Checklist> checklists = new List<Checklist>();
    private readonly string templatesFile = "templates.json";
    private readonly string checklistsFile = "checklists.json";
    private readonly JsonSerializerOptions options = new JsonSerializerOptions { WriteIndented = true };

    public App() => Load();

    private void Load()
    {
        if (File.Exists(templatesFile))
        {
            string json = File.ReadAllText(templatesFile);
            templates = JsonSerializer.Deserialize<List<Template>>(json) ?? new List<Template>();
        }
        if (File.Exists(checklistsFile))
        {
            string json = File.ReadAllText(checklistsFile);
            checklists = JsonSerializer.Deserialize<List<Checklist>>(json) ?? new List<Checklist>();
        }
    }

    private void Save()
    {
        File.WriteAllText(templatesFile, JsonSerializer.Serialize(templates, options));
        File.WriteAllText(checklistsFile, JsonSerializer.Serialize(checklists, options));
    }

    private Template GetTemplate(string name) => templates.FirstOrDefault(t => t.Name == name);
    private Checklist GetChecklist(string id) => checklists.FirstOrDefault(c => c.Id == id);

    public void TemplateCreate(string name, string description)
    {
        if (GetTemplate(name) != null)
        {
            Console.WriteLine($"Template '{name}' already exists.");
            return;
        }
        templates.Add(new Template { Name = name, Description = description });
        Save();
        Console.WriteLine($"✅ Template '{name}' created.");
    }

    public void TemplateAddItem(string name, string desc, string priority, string category, string notes)
    {
        var t = GetTemplate(name);
        if (t == null)
        {
            Console.WriteLine($"Template '{name}' not found.");
            return;
        }
        t.Items.Add(new Item { Description = desc, Priority = priority, Category = category, Notes = notes });
        Save();
        Console.WriteLine($"✅ Item added to '{name}'.");
    }

    public void TemplateList()
    {
        if (!templates.Any())
        {
            Console.WriteLine("No templates.");
            return;
        }
        Console.WriteLine("\n📋 Templates:");
        foreach (var t in templates)
            Console.WriteLine($"  {t.Name} – {t.Items.Count} items");
    }

    public void TemplateShow(string name)
    {
        var t = GetTemplate(name);
        if (t == null)
        {
            Console.WriteLine($"Template '{name}' not found.");
            return;
        }
        Console.WriteLine($"\n📋 Template: {t.Name}");
        if (!string.IsNullOrEmpty(t.Description)) Console.WriteLine($"Description: {t.Description}");
        Console.WriteLine("Items:");
        for (int i = 0; i < t.Items.Count; i++)
        {
            var item = t.Items[i];
            Console.Write($"  {i+1}. [{item.Priority}] {item.Description}");
            if (!string.IsNullOrEmpty(item.Category)) Console.Write($" ({item.Category})");
            Console.WriteLine();
        }
    }

    public void ChecklistGenerate(string templateName, string output)
    {
        var t = GetTemplate(templateName);
        if (t == null)
        {
            Console.WriteLine($"Template '{templateName}' not found.");
            return;
        }
        var items = t.Items.Select(item => new Item
        {
            Description = item.Description,
            Priority = item.Priority,
            Category = item.Category,
            Notes = item.Notes,
            Completed = false
        }).ToList();
        var c = new Checklist
        {
            Id = Guid.NewGuid().ToString().Substring(0, 8),
            TemplateName = templateName,
            Items = items,
            CreatedAt = DateTime.Now.ToString("o")
        };
        checklists.Add(c);
        Save();
        Console.WriteLine($"✅ Checklist generated (ID: {c.Id})");
        if (!string.IsNullOrEmpty(output))
        {
            File.WriteAllText(output, JsonSerializer.Serialize(c, options));
            Console.WriteLine($"   Exported to {output}");
        }
    }

    public void ChecklistList()
    {
        if (!checklists.Any())
        {
            Console.WriteLine("No checklists.");
            return;
        }
        Console.WriteLine("\n📋 Checklists:");
        foreach (var c in checklists)
        {
            int done = c.Items.Count(i => i.Completed);
            Console.WriteLine($"  {c.Id} – {c.TemplateName} ({done}/{c.Items.Count})");
        }
    }

    public void ChecklistShow(string id)
    {
        var c = GetChecklist(id);
        if (c == null)
        {
            Console.WriteLine($"Checklist '{id}' not found.");
            return;
        }
        int done = c.Items.Count(i => i.Completed);
        double pct = c.Items.Count > 0 ? (double)done / c.Items.Count * 100 : 0;
        Console.WriteLine($"\n📋 Checklist (ID: {c.Id})");
        Console.WriteLine($"Template: {c.TemplateName}");
        Console.WriteLine($"Progress: {done}/{c.Items.Count} ({pct:F1}%)");
        for (int i = 0; i < c.Items.Count; i++)
        {
            var item = c.Items[i];
            string status = item.Completed ? "[X]" : "[ ]";
            Console.Write($"  {i+1}. {status} {item.Description}");
            if (!string.IsNullOrEmpty(item.Category)) Console.Write($" ({item.Category})");
            Console.WriteLine();
        }
    }

    public void ChecklistCheck(string id, int index)
    {
        var c = GetChecklist(id);
        if (c == null)
        {
            Console.WriteLine($"Checklist '{id}' not found.");
            return;
        }
        if (index < 1 || index > c.Items.Count)
        {
            Console.WriteLine($"Invalid index. Must be 1..{c.Items.Count}");
            return;
        }
        var item = c.Items[index - 1];
        if (item.Completed)
        {
            Console.WriteLine($"Item {index} already completed.");
        }
        else
        {
            item.Completed = true;
            Save();
            Console.WriteLine($"✅ Item {index} marked as completed.");
        }
    }

    static void Main(string[] args)
    {
        if (args.Length < 1)
        {
            Console.WriteLine("Usage: ChecklistGenerator <command> [options]");
            return;
        }
        var app = new App();
        string cmd = args[0];
        switch (cmd)
        {
            case "template":
                if (args.Length < 2) { Console.WriteLine("template: create, add-item, list, show"); return; }
                string sub = args[1];
                switch (sub)
                {
                    case "create":
                        if (args.Length < 3) { Console.WriteLine("template create <name> [--description <desc>]"); return; }
                        string name = args[2];
                        string desc = "";
                        for (int i=3; i<args.Length; i++)
                            if (args[i] == "--description" && i+1 < args.Length) desc = args[++i];
                        app.TemplateCreate(name, desc);
                        break;
                    case "add-item":
                        if (args.Length < 4) { Console.WriteLine("template add-item <template_name> <description> [--priority <p>] [--category <c>] [--notes <n>]"); return; }
                        string tname = args[2];
                        string tdesc = args[3];
                        string priority = "medium", category = "", notes = "";
                        for (int i=4; i<args.Length; i++)
                        {
                            if (args[i] == "--priority" && i+1 < args.Length) priority = args[++i];
                            if (args[i] == "--category" && i+1 < args.Length) category = args[++i];
                            if (args[i] == "--notes" && i+1 < args.Length) notes = args[++i];
                        }
                        app.TemplateAddItem(tname, tdesc, priority, category, notes);
                        break;
                    case "list":
                        app.TemplateList();
                        break;
                    case "show":
                        if (args.Length < 3) { Console.WriteLine("template show <name>"); return; }
                        app.TemplateShow(args[2]);
                        break;
                    default:
                        Console.WriteLine("Unknown template subcommand");
                        break;
                }
                break;
            case "checklist":
                if (args.Length < 2) { Console.WriteLine("checklist: generate, list, show, check"); return; }
                string csub = args[1];
                switch (csub)
                {
                    case "generate":
                        if (args.Length < 3) { Console.WriteLine("checklist generate <template_name> [--output <file>]"); return; }
                        string tmpl = args[2];
                        string outfile = null;
                        for (int i=3; i<args.Length; i++)
                            if (args[i] == "--output" && i+1 < args.Length) outfile = args[++i];
                        app.ChecklistGenerate(tmpl, outfile);
                        break;
                    case "list":
                        app.ChecklistList();
                        break;
                    case "show":
                        if (args.Length < 3) { Console.WriteLine("checklist show <checklist_id>"); return; }
                        app.ChecklistShow(args[2]);
                        break;
                    case "check":
                        if (args.Length < 4) { Console.WriteLine("checklist check <checklist_id> <index>"); return; }
                        app.ChecklistCheck(args[2], int.Parse(args[3]));
                        break;
                    default:
                        Console.WriteLine("Unknown checklist subcommand");
                        break;
                }
                break;
            default:
                Console.WriteLine("Unknown command. Use template or checklist.");
                break;
        }
    }
}

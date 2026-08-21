// checklist_generator.go
package main

import (
	"encoding/json"
	"flag"
	"fmt"
	"os"
	"strings"
	"time"
	"github.com/google/uuid"
)

type Item struct {
	Description string `json:"description"`
	Priority    string `json:"priority"`
	Category    string `json:"category"`
	Notes       string `json:"notes"`
	Completed   bool   `json:"completed"`
}

type Template struct {
	Name        string `json:"name"`
	Description string `json:"description"`
	Items       []Item `json:"items"`
}

type Checklist struct {
	ID           string `json:"id"`
	TemplateName string `json:"template_name"`
	Items        []Item `json:"items"`
	CreatedAt    string `json:"created_at"`
}

type App struct {
	Templates  []Template  `json:"templates"`
	Checklists []Checklist `json:"checklists"`
}

func (a *App) load() {
	data, _ := os.ReadFile("templates.json")
	if len(data) > 0 {
		json.Unmarshal(data, &a.Templates)
	}
	data, _ = os.ReadFile("checklists.json")
	if len(data) > 0 {
		json.Unmarshal(data, &a.Checklists)
	}
}

func (a *App) save() {
	data, _ := json.MarshalIndent(a.Templates, "", "  ")
	os.WriteFile("templates.json", data, 0644)
	data, _ = json.MarshalIndent(a.Checklists, "", "  ")
	os.WriteFile("checklists.json", data, 0644)
}

func (a *App) getTemplate(name string) *Template {
	for i := range a.Templates {
		if a.Templates[i].Name == name {
			return &a.Templates[i]
		}
	}
	return nil
}

func (a *App) getChecklist(id string) *Checklist {
	for i := range a.Checklists {
		if a.Checklists[i].ID == id {
			return &a.Checklists[i]
		}
	}
	return nil
}

func (a *App) templateCreate(name, description string) {
	if a.getTemplate(name) != nil {
		fmt.Printf("Template '%s' already exists.\n", name)
		return
	}
	a.Templates = append(a.Templates, Template{Name: name, Description: description})
	a.save()
	fmt.Printf("✅ Template '%s' created.\n", name)
}

func (a *App) templateAddItem(name, description, priority, category, notes string) {
	t := a.getTemplate(name)
	if t == nil {
		fmt.Printf("Template '%s' not found.\n", name)
		return
	}
	t.Items = append(t.Items, Item{Description: description, Priority: priority, Category: category, Notes: notes})
	a.save()
	fmt.Printf("✅ Item added to '%s'.\n", name)
}

func (a *App) templateList() {
	if len(a.Templates) == 0 {
		fmt.Println("No templates.")
		return
	}
	fmt.Println("\n📋 Templates:")
	for _, t := range a.Templates {
		fmt.Printf("  %s – %d items\n", t.Name, len(t.Items))
	}
}

func (a *App) templateShow(name string) {
	t := a.getTemplate(name)
	if t == nil {
		fmt.Printf("Template '%s' not found.\n", name)
		return
	}
	fmt.Printf("\n📋 Template: %s\n", t.Name)
	if t.Description != "" {
		fmt.Printf("Description: %s\n", t.Description)
	}
	fmt.Println("Items:")
	for i, item := range t.Items {
		fmt.Printf("  %d. [%s] %s", i+1, item.Priority, item.Description)
		if item.Category != "" {
			fmt.Printf(" (%s)", item.Category)
		}
		fmt.Println()
	}
}

func (a *App) checklistGenerate(templateName, output string) {
	t := a.getTemplate(templateName)
	if t == nil {
		fmt.Printf("Template '%s' not found.\n", templateName)
		return
	}
	var items []Item
	for _, it := range t.Items {
		items = append(items, Item{
			Description: it.Description,
			Priority:    it.Priority,
			Category:    it.Category,
			Notes:       it.Notes,
			Completed:   false,
		})
	}
	c := Checklist{
		ID:           uuid.New().String()[:8],
		TemplateName: templateName,
		Items:        items,
		CreatedAt:    time.Now().Format(time.RFC3339),
	}
	a.Checklists = append(a.Checklists, c)
	a.save()
	fmt.Printf("✅ Checklist generated (ID: %s)\n", c.ID)
	if output != "" {
		data, _ := json.MarshalIndent(c, "", "  ")
		os.WriteFile(output, data, 0644)
		fmt.Printf("   Exported to %s\n", output)
	}
}

func (a *App) checklistList() {
	if len(a.Checklists) == 0 {
		fmt.Println("No checklists.")
		return
	}
	fmt.Println("\n📋 Checklists:")
	for _, c := range a.Checklists {
		total := len(c.Items)
		done := 0
		for _, it := range c.Items {
			if it.Completed {
				done++
			}
		}
		fmt.Printf("  %s – %s (%d/%d)\n", c.ID, c.TemplateName, done, total)
	}
}

func (a *App) checklistShow(id string) {
	c := a.getChecklist(id)
	if c == nil {
		fmt.Printf("Checklist '%s' not found.\n", id)
		return
	}
	total := len(c.Items)
	done := 0
	for _, it := range c.Items {
		if it.Completed {
			done++
		}
	}
	pct := 0.0
	if total > 0 {
		pct = float64(done) / float64(total) * 100
	}
	fmt.Printf("\n📋 Checklist (ID: %s)\n", c.ID)
	fmt.Printf("Template: %s\n", c.TemplateName)
	fmt.Printf("Progress: %d/%d (%.1f%%)\n", done, total, pct)
	for i, item := range c.Items {
		status := "[ ]"
		if item.Completed {
			status = "[X]"
		}
		fmt.Printf("  %d. %s %s", i+1, status, item.Description)
		if item.Category != "" {
			fmt.Printf(" (%s)", item.Category)
		}
		fmt.Println()
	}
}

func (a *App) checklistCheck(id string, index int) {
	c := a.getChecklist(id)
	if c == nil {
		fmt.Printf("Checklist '%s' not found.\n", id)
		return
	}
	if index < 1 || index > len(c.Items) {
		fmt.Printf("Invalid index. Must be 1..%d\n", len(c.Items))
		return
	}
	item := &c.Items[index-1]
	if item.Completed {
		fmt.Printf("Item %d already completed.\n", index)
	} else {
		item.Completed = true
		a.save()
		fmt.Printf("✅ Item %d marked as completed.\n", index)
	}
}

func main() {
	if len(os.Args) < 2 {
		fmt.Println("Usage: checklist_generator <command> [options]")
		return
	}
	app := &App{}
	app.load()
	cmd := os.Args[1]

	switch cmd {
	case "template":
		if len(os.Args) < 3 {
			fmt.Println("template: create, add-item, list, show")
			return
		}
		sub := os.Args[2]
		switch sub {
		case "create":
			if len(os.Args) < 4 {
				fmt.Println("template create <name> [--description <desc>]")
				return
			}
			name := os.Args[3]
			desc := ""
			for i := 4; i < len(os.Args); i++ {
				if os.Args[i] == "--description" && i+1 < len(os.Args) {
					desc = os.Args[i+1]
					i++
				}
			}
			app.templateCreate(name, desc)
		case "add-item":
			if len(os.Args) < 5 {
				fmt.Println("template add-item <template_name> <description> [--priority <p>] [--category <c>] [--notes <n>]")
				return
			}
			name := os.Args[3]
			desc := os.Args[4]
			priority := "medium"
			category := ""
			notes := ""
			for i := 5; i < len(os.Args); i++ {
				if os.Args[i] == "--priority" && i+1 < len(os.Args) {
					priority = os.Args[i+1]
					i++
				}
				if os.Args[i] == "--category" && i+1 < len(os.Args) {
					category = os.Args[i+1]
					i++
				}
				if os.Args[i] == "--notes" && i+1 < len(os.Args) {
					notes = os.Args[i+1]
					i++
				}
			}
			app.templateAddItem(name, desc, priority, category, notes)
		case "list":
			app.templateList()
		case "show":
			if len(os.Args) < 4 {
				fmt.Println("template show <name>")
				return
			}
			app.templateShow(os.Args[3])
		default:
			fmt.Println("Unknown template subcommand")
		}
	case "checklist":
		if len(os.Args) < 3 {
			fmt.Println("checklist: generate, list, show, check")
			return
		}
		sub := os.Args[2]
		switch sub {
		case "generate":
			if len(os.Args) < 4 {
				fmt.Println("checklist generate <template_name> [--output <file>]")
				return
			}
			name := os.Args[3]
			output := ""
			for i := 4; i < len(os.Args); i++ {
				if os.Args[i] == "--output" && i+1 < len(os.Args) {
					output = os.Args[i+1]
					i++
				}
			}
			app.checklistGenerate(name, output)
		case "list":
			app.checklistList()
		case "show":
			if len(os.Args) < 4 {
				fmt.Println("checklist show <checklist_id>")
				return
			}
			app.checklistShow(os.Args[3])
		case "check":
			if len(os.Args) < 5 {
				fmt.Println("checklist check <checklist_id> <index>")
				return
			}
			id := os.Args[3]
			idx := 0
			fmt.Sscanf(os.Args[4], "%d", &idx)
			app.checklistCheck(id, idx)
		default:
			fmt.Println("Unknown checklist subcommand")
		}
	default:
		fmt.Println("Unknown command. Use template or checklist.")
	}
}

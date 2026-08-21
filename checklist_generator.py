# checklist_generator.py
import json
import os
import uuid
import argparse
from datetime import datetime

TEMPLATES_FILE = "templates.json"
CHECKLISTS_FILE = "checklists.json"

class Item:
    def __init__(self, description, priority="medium", category="", notes=""):
        self.description = description
        self.priority = priority  # high, medium, low
        self.category = category
        self.notes = notes
        self.completed = False

    def to_dict(self):
        return {
            "description": self.description,
            "priority": self.priority,
            "category": self.category,
            "notes": self.notes,
            "completed": self.completed,
        }

    @classmethod
    def from_dict(cls, data):
        item = cls(data["description"], data["priority"], data["category"], data["notes"])
        item.completed = data.get("completed", False)
        return item

class Template:
    def __init__(self, name, description=""):
        self.name = name
        self.description = description
        self.items = []  # list of Item

    def to_dict(self):
        return {
            "name": self.name,
            "description": self.description,
            "items": [i.to_dict() for i in self.items],
        }

    @classmethod
    def from_dict(cls, data):
        t = cls(data["name"], data["description"])
        t.items = [Item.from_dict(i) for i in data.get("items", [])]
        return t

class Checklist:
    def __init__(self, template_name, items, checklist_id=None):
        self.id = checklist_id or str(uuid.uuid4())[:8]
        self.template_name = template_name
        self.items = items  # list of Item (with completed flags)
        self.created_at = datetime.now().isoformat()

    def to_dict(self):
        return {
            "id": self.id,
            "template_name": self.template_name,
            "items": [i.to_dict() for i in self.items],
            "created_at": self.created_at,
        }

    @classmethod
    def from_dict(cls, data):
        c = cls(data["template_name"], [Item.from_dict(i) for i in data["items"]], data["id"])
        c.created_at = data.get("created_at", datetime.now().isoformat())
        return c

class App:
    def __init__(self):
        self.templates = []
        self.checklists = []
        self.load()

    def load(self):
        if os.path.exists(TEMPLATES_FILE):
            with open(TEMPLATES_FILE, "r") as f:
                data = json.load(f)
                self.templates = [Template.from_dict(t) for t in data]
        if os.path.exists(CHECKLISTS_FILE):
            with open(CHECKLISTS_FILE, "r") as f:
                data = json.load(f)
                self.checklists = [Checklist.from_dict(c) for c in data]

    def save(self):
        with open(TEMPLATES_FILE, "w") as f:
            json.dump([t.to_dict() for t in self.templates], f, indent=2)
        with open(CHECKLISTS_FILE, "w") as f:
            json.dump([c.to_dict() for c in self.checklists], f, indent=2)

    def get_template(self, name):
        for t in self.templates:
            if t.name == name:
                return t
        return None

    def get_checklist(self, cid):
        for c in self.checklists:
            if c.id == cid:
                return c
        return None

    def template_create(self, name, description=""):
        if self.get_template(name):
            print(f"Template '{name}' already exists.")
            return
        t = Template(name, description)
        self.templates.append(t)
        self.save()
        print(f"✅ Template '{name}' created.")

    def template_add_item(self, name, description, priority="medium", category="", notes=""):
        t = self.get_template(name)
        if not t:
            print(f"Template '{name}' not found.")
            return
        item = Item(description, priority, category, notes)
        t.items.append(item)
        self.save()
        print(f"✅ Item added to '{name}'.")

    def template_list(self):
        if not self.templates:
            print("No templates.")
            return
        print("\n📋 Templates:")
        for t in self.templates:
            print(f"  {t.name} – {len(t.items)} items")

    def template_show(self, name):
        t = self.get_template(name)
        if not t:
            print(f"Template '{name}' not found.")
            return
        print(f"\n📋 Template: {t.name}")
        if t.description:
            print(f"Description: {t.description}")
        print("Items:")
        for i, item in enumerate(t.items, 1):
            print(f"  {i}. [{item.priority}] {item.description} {f'({item.category})' if item.category else ''}")

    def checklist_generate(self, template_name, output=None):
        t = self.get_template(template_name)
        if not t:
            print(f"Template '{template_name}' not found.")
            return
        # Copy items (reset completed)
        items = []
        for item in t.items:
            new_item = Item(item.description, item.priority, item.category, item.notes)
            new_item.completed = False
            items.append(new_item)
        c = Checklist(template_name, items)
        self.checklists.append(c)
        self.save()
        print(f"✅ Checklist generated (ID: {c.id})")
        if output:
            with open(output, "w") as f:
                json.dump(c.to_dict(), f, indent=2)
            print(f"   Exported to {output}")

    def checklist_list(self):
        if not self.checklists:
            print("No checklists.")
            return
        print("\n📋 Checklists:")
        for c in self.checklists:
            total = len(c.items)
            done = sum(1 for i in c.items if i.completed)
            print(f"  {c.id} – {c.template_name} ({done}/{total})")

    def checklist_show(self, cid):
        c = self.get_checklist(cid)
        if not c:
            print(f"Checklist '{cid}' not found.")
            return
        total = len(c.items)
        done = sum(1 for i in c.items if i.completed)
        pct = (done / total * 100) if total else 0
        print(f"\n📋 Checklist (ID: {c.id})")
        print(f"Template: {c.template_name}")
        print(f"Progress: {done}/{total} ({pct:.1f}%)")
        for i, item in enumerate(c.items, 1):
            status = "[X]" if item.completed else "[ ]"
            print(f"  {i}. {status} {item.description} {f'({item.category})' if item.category else ''}")

    def checklist_check(self, cid, index):
        c = self.get_checklist(cid)
        if not c:
            print(f"Checklist '{cid}' not found.")
            return
        if index < 1 or index > len(c.items):
            print(f"Invalid index. Must be 1..{len(c.items)}")
            return
        item = c.items[index - 1]
        if item.completed:
            print(f"Item {index} already completed.")
        else:
            item.completed = True
            self.save()
            print(f"✅ Item {index} marked as completed.")

def main():
    parser = argparse.ArgumentParser(description="Checklist Generator")
    subparsers = parser.add_subparsers(dest="cmd", required=True)

    # Template commands
    template_parser = subparsers.add_parser("template")
    template_sub = template_parser.add_subparsers(dest="subcmd", required=True)
    create_parser = template_sub.add_parser("create")
    create_parser.add_argument("name")
    create_parser.add_argument("--description", default="")
    add_parser = template_sub.add_parser("add-item")
    add_parser.add_argument("name")
    add_parser.add_argument("description")
    add_parser.add_argument("--priority", choices=["high", "medium", "low"], default="medium")
    add_parser.add_argument("--category", default="")
    add_parser.add_argument("--notes", default="")
    template_sub.add_parser("list")
    show_parser = template_sub.add_parser("show")
    show_parser.add_argument("name")

    # Checklist commands
    checklist_parser = subparsers.add_parser("checklist")
    checklist_sub = checklist_parser.add_subparsers(dest="subcmd", required=True)
    gen_parser = checklist_sub.add_parser("generate")
    gen_parser.add_argument("template_name")
    gen_parser.add_argument("--output", help="Export to file")
    checklist_sub.add_parser("list")
    show_check_parser = checklist_sub.add_parser("show")
    show_check_parser.add_argument("checklist_id")
    check_parser = checklist_sub.add_parser("check")
    check_parser.add_argument("checklist_id")
    check_parser.add_argument("index", type=int)

    args = parser.parse_args()
    app = App()

    if args.cmd == "template":
        if args.subcmd == "create":
            app.template_create(args.name, args.description)
        elif args.subcmd == "add-item":
            app.template_add_item(args.name, args.description, args.priority, args.category, args.notes)
        elif args.subcmd == "list":
            app.template_list()
        elif args.subcmd == "show":
            app.template_show(args.name)
    elif args.cmd == "checklist":
        if args.subcmd == "generate":
            app.checklist_generate(args.template_name, args.output)
        elif args.subcmd == "list":
            app.checklist_list()
        elif args.subcmd == "show":
            app.checklist_show(args.checklist_id)
        elif args.subcmd == "check":
            app.checklist_check(args.checklist_id, args.index)

if __name__ == "__main__":
    main()

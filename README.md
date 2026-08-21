📋 Customizable Checklist Generator
Create, manage, and generate checklists from customizable templates – right from your terminal.
8 languages – pick your favorite!

✨ Features
📝 Create templates – name, description, and a list of items

🏷️ Add items with priority (high/medium/low), category, and optional notes

📂 List & view templates – see all templates and their contents

🔄 Generate checklists from a template – copy items and start tracking

✅ Check off items – mark items as done in a generated checklist

📊 View checklist progress – see how many items are completed

💾 Persistent storage – templates and checklists saved as JSON

🖥️ Cross‑platform CLI – works on Windows, macOS, and Linux

🚀 Usage
All implementations follow the same CLI commands:

Templates
bash
# Create a new template
<command> template create "Weekend Trip" --description "Packing list for a short trip"

# Add an item to a template
<command> template add-item "Weekend Trip" "Passport" --priority high --category "Documents"

# List all templates
<command> template list

# Show a template with its items
<command> template show "Weekend Trip"
Checklists
bash
# Generate a checklist from a template
<command> checklist generate "Weekend Trip" --output trip_checklist.json

# List all generated checklists
<command> checklist list

# Mark an item as completed (use index from `checklist show`)
<command> checklist check <checklist_id> 1

# Show a checklist with current status
<command> checklist show <checklist_id>
📸 Example Output
text
📋 Template: Weekend Trip
Description: Packing list for a short trip
Items:
  1. [high] Passport (Documents)
  2. [medium] Toothbrush (Hygiene)
  3. [low] Snacks (Food)

📋 Checklist (ID: abc123)
Template: Weekend Trip
Progress: 1/3 (33%)
  1. [X] Passport (Documents)
  2. [ ] Toothbrush (Hygiene)
  3. [ ] Snacks (Food)
📁 Repository Structure
text
.
├── README.md
├── python/
│   └── checklist_generator.py
├── go/
│   └── checklist_generator.go
├── javascript/
│   └── checklist_generator.js
├── ruby/
│   └── checklist_generator.rb
├── php/
│   └── checklist_generator.php
├── java/
│   └── ChecklistGenerator.java
├── csharp/
│   └── ChecklistGenerator.cs
└── cpp/
    └── checklist_generator.cpp

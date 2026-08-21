// checklist_generator.js
#!/usr/bin/env node
const fs = require('fs');
const { program } = require('commander');
const { v4: uuidv4 } = require('uuid');

const TEMPLATES_FILE = 'templates.json';
const CHECKLISTS_FILE = 'checklists.json';

class Item {
    constructor(description, priority = 'medium', category = '', notes = '') {
        this.description = description;
        this.priority = priority;
        this.category = category;
        this.notes = notes;
        this.completed = false;
    }

    toJSON() {
        return { ...this };
    }

    static fromJSON(data) {
        const item = new Item(data.description, data.priority, data.category, data.notes);
        item.completed = data.completed || false;
        return item;
    }
}

class Template {
    constructor(name, description = '') {
        this.name = name;
        this.description = description;
        this.items = [];
    }

    toJSON() {
        return { name: this.name, description: this.description, items: this.items.map(i => i.toJSON()) };
    }

    static fromJSON(data) {
        const t = new Template(data.name, data.description);
        t.items = data.items.map(i => Item.fromJSON(i));
        return t;
    }
}

class Checklist {
    constructor(templateName, items, id = null) {
        this.id = id || uuidv4().slice(0, 8);
        this.templateName = templateName;
        this.items = items; // array of Item
        this.createdAt = new Date().toISOString();
    }

    toJSON() {
        return {
            id: this.id,
            templateName: this.templateName,
            items: this.items.map(i => i.toJSON()),
            createdAt: this.createdAt,
        };
    }

    static fromJSON(data) {
        const items = data.items.map(i => Item.fromJSON(i));
        const c = new Checklist(data.templateName, items, data.id);
        c.createdAt = data.createdAt || new Date().toISOString();
        return c;
    }
}

class App {
    constructor() {
        this.templates = [];
        this.checklists = [];
        this.load();
    }

    load() {
        try {
            if (fs.existsSync(TEMPLATES_FILE)) {
                const data = JSON.parse(fs.readFileSync(TEMPLATES_FILE));
                this.templates = data.map(t => Template.fromJSON(t));
            }
            if (fs.existsSync(CHECKLISTS_FILE)) {
                const data = JSON.parse(fs.readFileSync(CHECKLISTS_FILE));
                this.checklists = data.map(c => Checklist.fromJSON(c));
            }
        } catch (e) { }
    }

    save() {
        fs.writeFileSync(TEMPLATES_FILE, JSON.stringify(this.templates.map(t => t.toJSON()), null, 2));
        fs.writeFileSync(CHECKLISTS_FILE, JSON.stringify(this.checklists.map(c => c.toJSON()), null, 2));
    }

    getTemplate(name) {
        return this.templates.find(t => t.name === name);
    }

    getChecklist(id) {
        return this.checklists.find(c => c.id === id);
    }

    templateCreate(name, description = '') {
        if (this.getTemplate(name)) {
            console.log(`Template '${name}' already exists.`);
            return;
        }
        this.templates.push(new Template(name, description));
        this.save();
        console.log(`✅ Template '${name}' created.`);
    }

    templateAddItem(name, description, priority = 'medium', category = '', notes = '') {
        const t = this.getTemplate(name);
        if (!t) {
            console.log(`Template '${name}' not found.`);
            return;
        }
        t.items.push(new Item(description, priority, category, notes));
        this.save();
        console.log(`✅ Item added to '${name}'.`);
    }

    templateList() {
        if (!this.templates.length) {
            console.log('No templates.');
            return;
        }
        console.log('\n📋 Templates:');
        this.templates.forEach(t => console.log(`  ${t.name} – ${t.items.length} items`));
    }

    templateShow(name) {
        const t = this.getTemplate(name);
        if (!t) {
            console.log(`Template '${name}' not found.`);
            return;
        }
        console.log(`\n📋 Template: ${t.name}`);
        if (t.description) console.log(`Description: ${t.description}`);
        console.log('Items:');
        t.items.forEach((item, i) => {
            console.log(`  ${i+1}. [${item.priority}] ${item.description}${item.category ? ` (${item.category})` : ''}`);
        });
    }

    checklistGenerate(templateName, output = null) {
        const t = this.getTemplate(templateName);
        if (!t) {
            console.log(`Template '${templateName}' not found.`);
            return;
        }
        const items = t.items.map(item => {
            const newItem = new Item(item.description, item.priority, item.category, item.notes);
            newItem.completed = false;
            return newItem;
        });
        const c = new Checklist(templateName, items);
        this.checklists.push(c);
        this.save();
        console.log(`✅ Checklist generated (ID: ${c.id})`);
        if (output) {
            fs.writeFileSync(output, JSON.stringify(c.toJSON(), null, 2));
            console.log(`   Exported to ${output}`);
        }
    }

    checklistList() {
        if (!this.checklists.length) {
            console.log('No checklists.');
            return;
        }
        console.log('\n📋 Checklists:');
        this.checklists.forEach(c => {
            const total = c.items.length;
            const done = c.items.filter(i => i.completed).length;
            console.log(`  ${c.id} – ${c.templateName} (${done}/${total})`);
        });
    }

    checklistShow(id) {
        const c = this.getChecklist(id);
        if (!c) {
            console.log(`Checklist '${id}' not found.`);
            return;
        }
        const total = c.items.length;
        const done = c.items.filter(i => i.completed).length;
        const pct = total ? (done / total * 100).toFixed(1) : 0;
        console.log(`\n📋 Checklist (ID: ${c.id})`);
        console.log(`Template: ${c.templateName}`);
        console.log(`Progress: ${done}/${total} (${pct}%)`);
        c.items.forEach((item, i) => {
            const status = item.completed ? '[X]' : '[ ]';
            console.log(`  ${i+1}. ${status} ${item.description}${item.category ? ` (${item.category})` : ''}`);
        });
    }

    checklistCheck(id, index) {
        const c = this.getChecklist(id);
        if (!c) {
            console.log(`Checklist '${id}' not found.`);
            return;
        }
        if (index < 1 || index > c.items.length) {
            console.log(`Invalid index. Must be 1..${c.items.length}`);
            return;
        }
        const item = c.items[index - 1];
        if (item.completed) {
            console.log(`Item ${index} already completed.`);
        } else {
            item.completed = true;
            this.save();
            console.log(`✅ Item ${index} marked as completed.`);
        }
    }
}

program
    .command('template create <name>')
    .option('--description <desc>', 'Description')
    .action((name, opts) => {
        const app = new App();
        app.templateCreate(name, opts.description || '');
    });

program
    .command('template add-item <name> <description>')
    .option('--priority <p>', 'high, medium, low', 'medium')
    .option('--category <c>', 'Category')
    .option('--notes <n>', 'Notes')
    .action((name, desc, opts) => {
        const app = new App();
        app.templateAddItem(name, desc, opts.priority, opts.category || '', opts.notes || '');
    });

program
    .command('template list')
    .action(() => {
        const app = new App();
        app.templateList();
    });

program
    .command('template show <name>')
    .action((name) => {
        const app = new App();
        app.templateShow(name);
    });

program
    .command('checklist generate <template_name>')
    .option('--output <file>', 'Export to file')
    .action((templateName, opts) => {
        const app = new App();
        app.checklistGenerate(templateName, opts.output || null);
    });

program
    .command('checklist list')
    .action(() => {
        const app = new App();
        app.checklistList();
    });

program
    .command('checklist show <checklist_id>')
    .action((id) => {
        const app = new App();
        app.checklistShow(id);
    });

program
    .command('checklist check <checklist_id> <index>')
    .action((id, index) => {
        const app = new App();
        app.checklistCheck(id, parseInt(index));
    });

program.parse(process.argv);

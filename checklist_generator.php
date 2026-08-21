# checklist_generator.php
#!/usr/bin/env php
<?php

define('TEMPLATES_FILE', 'templates.json');
define('CHECKLISTS_FILE', 'checklists.json');

class Item {
    public $description;
    public $priority;
    public $category;
    public $notes;
    public $completed;

    function __construct($description, $priority = 'medium', $category = '', $notes = '') {
        $this->description = $description;
        $this->priority = $priority;
        $this->category = $category;
        $this->notes = $notes;
        $this->completed = false;
    }

    function toArray() {
        return [
            'description' => $this->description,
            'priority' => $this->priority,
            'category' => $this->category,
            'notes' => $this->notes,
            'completed' => $this->completed
        ];
    }

    static function fromArray($data) {
        $item = new self($data['description'], $data['priority'], $data['category'], $data['notes']);
        $item->completed = $data['completed'] ?? false;
        return $item;
    }
}

class Template {
    public $name;
    public $description;
    public $items = [];

    function __construct($name, $description = '') {
        $this->name = $name;
        $this->description = $description;
    }

    function toArray() {
        return [
            'name' => $this->name,
            'description' => $this->description,
            'items' => array_map(function($i) { return $i->toArray(); }, $this->items)
        ];
    }

    static function fromArray($data) {
        $t = new self($data['name'], $data['description']);
        $t->items = array_map(function($i) { return Item::fromArray($i); }, $data['items']);
        return $t;
    }
}

class Checklist {
    public $id;
    public $templateName;
    public $items;
    public $createdAt;

    function __construct($templateName, $items, $id = null) {
        $this->id = $id ?: substr(bin2hex(random_bytes(4)), 0, 8);
        $this->templateName = $templateName;
        $this->items = $items;
        $this->createdAt = date('c');
    }

    function toArray() {
        return [
            'id' => $this->id,
            'template_name' => $this->templateName,
            'items' => array_map(function($i) { return $i->toArray(); }, $this->items),
            'created_at' => $this->createdAt
        ];
    }

    static function fromArray($data) {
        $items = array_map(function($i) { return Item::fromArray($i); }, $data['items']);
        $c = new self($data['template_name'], $items, $data['id']);
        $c->createdAt = $data['created_at'] ?? date('c');
        return $c;
    }
}

class App {
    private $templates = [];
    private $checklists = [];

    function __construct() {
        $this->load();
    }

    function load() {
        if (file_exists(TEMPLATES_FILE)) {
            $data = json_decode(file_get_contents(TEMPLATES_FILE), true);
            $this->templates = array_map(function($t) { return Template::fromArray($t); }, $data);
        }
        if (file_exists(CHECKLISTS_FILE)) {
            $data = json_decode(file_get_contents(CHECKLISTS_FILE), true);
            $this->checklists = array_map(function($c) { return Checklist::fromArray($c); }, $data);
        }
    }

    function save() {
        file_put_contents(TEMPLATES_FILE, json_encode(array_map(function($t) { return $t->toArray(); }, $this->templates), JSON_PRETTY_PRINT));
        file_put_contents(CHECKLISTS_FILE, json_encode(array_map(function($c) { return $c->toArray(); }, $this->checklists), JSON_PRETTY_PRINT));
    }

    function getTemplate($name) {
        foreach ($this->templates as $t) {
            if ($t->name == $name) return $t;
        }
        return null;
    }

    function getChecklist($id) {
        foreach ($this->checklists as $c) {
            if ($c->id == $id) return $c;
        }
        return null;
    }

    function templateCreate($name, $description = '') {
        if ($this->getTemplate($name)) {
            echo "Template '$name' already exists.\n";
            return;
        }
        $this->templates[] = new Template($name, $description);
        $this->save();
        echo "✅ Template '$name' created.\n";
    }

    function templateAddItem($name, $description, $priority = 'medium', $category = '', $notes = '') {
        $t = $this->getTemplate($name);
        if (!$t) {
            echo "Template '$name' not found.\n";
            return;
        }
        $t->items[] = new Item($description, $priority, $category, $notes);
        $this->save();
        echo "✅ Item added to '$name'.\n";
    }

    function templateList() {
        if (empty($this->templates)) {
            echo "No templates.\n";
            return;
        }
        echo "\n📋 Templates:\n";
        foreach ($this->templates as $t) {
            echo "  {$t->name} – " . count($t->items) . " items\n";
        }
    }

    function templateShow($name) {
        $t = $this->getTemplate($name);
        if (!$t) {
            echo "Template '$name' not found.\n";
            return;
        }
        echo "\n📋 Template: {$t->name}\n";
        if ($t->description) echo "Description: {$t->description}\n";
        echo "Items:\n";
        foreach ($t->items as $i => $item) {
            echo "  " . ($i+1) . ". [{$item->priority}] {$item->description}";
            if ($item->category) echo " ({$item->category})";
            echo "\n";
        }
    }

    function checklistGenerate($templateName, $output = null) {
        $t = $this->getTemplate($templateName);
        if (!$t) {
            echo "Template '$templateName' not found.\n";
            return;
        }
        $items = array_map(function($item) {
            return new Item($item->description, $item->priority, $item->category, $item->notes);
        }, $t->items);
        $c = new Checklist($templateName, $items);
        $this->checklists[] = $c;
        $this->save();
        echo "✅ Checklist generated (ID: {$c->id})\n";
        if ($output) {
            file_put_contents($output, json_encode($c->toArray(), JSON_PRETTY_PRINT));
            echo "   Exported to $output\n";
        }
    }

    function checklistList() {
        if (empty($this->checklists)) {
            echo "No checklists.\n";
            return;
        }
        echo "\n📋 Checklists:\n";
        foreach ($this->checklists as $c) {
            $total = count($c->items);
            $done = 0;
            foreach ($c->items as $item) if ($item->completed) $done++;
            echo "  {$c->id} – {$c->templateName} ($done/$total)\n";
        }
    }

    function checklistShow($id) {
        $c = $this->getChecklist($id);
        if (!$c) {
            echo "Checklist '$id' not found.\n";
            return;
        }
        $total = count($c->items);
        $done = 0;
        foreach ($c->items as $item) if ($item->completed) $done++;
        $pct = $total > 0 ? round($done / $total * 100, 1) : 0;
        echo "\n📋 Checklist (ID: {$c->id})\n";
        echo "Template: {$c->templateName}\n";
        echo "Progress: $done/$total ($pct%)\n";
        foreach ($c->items as $i => $item) {
            $status = $item->completed ? '[X]' : '[ ]';
            echo "  " . ($i+1) . ". $status {$item->description}";
            if ($item->category) echo " ({$item->category})";
            echo "\n";
        }
    }

    function checklistCheck($id, $index) {
        $c = $this->getChecklist($id);
        if (!$c) {
            echo "Checklist '$id' not found.\n";
            return;
        }
        if ($index < 1 || $index > count($c->items)) {
            echo "Invalid index. Must be 1.." . count($c->items) . "\n";
            return;
        }
        $item = &$c->items[$index - 1];
        if ($item->completed) {
            echo "Item $index already completed.\n";
        } else {
            $item->completed = true;
            $this->save();
            echo "✅ Item $index marked as completed.\n";
        }
    }
}

if ($argc < 2) {
    die("Usage: php checklist_generator.php <command> [options]\n");
}
$app = new App();
$cmd = $argv[1];

switch ($cmd) {
    case 'template':
        if ($argc < 3) die("template: create, add-item, list, show\n");
        $sub = $argv[2];
        switch ($sub) {
            case 'create':
                if ($argc < 4) die("template create <name> [--description <desc>]\n");
                $name = $argv[3];
                $desc = '';
                for ($i=4; $i<$argc; $i++) {
                    if ($argv[$i] == '--description' && isset($argv[$i+1])) {
                        $desc = $argv[$i+1];
                        $i++;
                    }
                }
                $app->templateCreate($name, $desc);
                break;
            case 'add-item':
                if ($argc < 5) die("template add-item <template_name> <description> [--priority <p>] [--category <c>] [--notes <n>]\n");
                $name = $argv[3];
                $desc = $argv[4];
                $priority = 'medium'; $category = ''; $notes = '';
                for ($i=5; $i<$argc; $i++) {
                    if ($argv[$i] == '--priority' && isset($argv[$i+1])) { $priority = $argv[++$i]; }
                    if ($argv[$i] == '--category' && isset($argv[$i+1])) { $category = $argv[++$i]; }
                    if ($argv[$i] == '--notes' && isset($argv[$i+1])) { $notes = $argv[++$i]; }
                }
                $app->templateAddItem($name, $desc, $priority, $category, $notes);
                break;
            case 'list':
                $app->templateList();
                break;
            case 'show':
                if ($argc < 4) die("template show <name>\n");
                $app->templateShow($argv[3]);
                break;
            default:
                echo "Unknown template subcommand\n";
        }
        break;
    case 'checklist':
        if ($argc < 3) die("checklist: generate, list, show, check\n");
        $sub = $argv[2];
        switch ($sub) {
            case 'generate':
                if ($argc < 4) die("checklist generate <template_name> [--output <file>]\n");
                $templateName = $argv[3];
                $output = null;
                for ($i=4; $i<$argc; $i++) {
                    if ($argv[$i] == '--output' && isset($argv[$i+1])) {
                        $output = $argv[++$i];
                    }
                }
                $app->checklistGenerate($templateName, $output);
                break;
            case 'list':
                $app->checklistList();
                break;
            case 'show':
                if ($argc < 4) die("checklist show <checklist_id>\n");
                $app->checklistShow($argv[3]);
                break;
            case 'check':
                if ($argc < 5) die("checklist check <checklist_id> <index>\n");
                $app->checklistCheck($argv[3], (int)$argv[4]);
                break;
            default:
                echo "Unknown checklist subcommand\n";
        }
        break;
    default:
        echo "Unknown command. Use template or checklist.\n";
}
?>

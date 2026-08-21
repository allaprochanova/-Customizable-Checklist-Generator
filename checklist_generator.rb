# checklist_generator.rb
#!/usr/bin/env ruby
require 'json'
require 'securerandom'
require 'optparse'

TEMPLATES_FILE = 'templates.json'
CHECKLISTS_FILE = 'checklists.json'

class Item
  attr_accessor :description, :priority, :category, :notes, :completed

  def initialize(description, priority = 'medium', category = '', notes = '')
    @description = description
    @priority = priority
    @category = category
    @notes = notes
    @completed = false
  end

  def to_hash
    { description: @description, priority: @priority, category: @category, notes: @notes, completed: @completed }
  end

  def self.from_hash(h)
    item = new(h['description'], h['priority'], h['category'], h['notes'])
    item.completed = h['completed'] || false
    item
  end
end

class Template
  attr_accessor :name, :description, :items

  def initialize(name, description = '')
    @name = name
    @description = description
    @items = []
  end

  def to_hash
    { name: @name, description: @description, items: @items.map(&:to_hash) }
  end

  def self.from_hash(h)
    t = new(h['name'], h['description'])
    t.items = h['items'].map { |i| Item.from_hash(i) }
    t
  end
end

class Checklist
  attr_accessor :id, :template_name, :items, :created_at

  def initialize(template_name, items, id = nil)
    @id = id || SecureRandom.hex(4)
    @template_name = template_name
    @items = items
    @created_at = Time.now.iso8601
  end

  def to_hash
    { id: @id, template_name: @template_name, items: @items.map(&:to_hash), created_at: @created_at }
  end

  def self.from_hash(h)
    items = h['items'].map { |i| Item.from_hash(i) }
    c = new(h['template_name'], items, h['id'])
    c.created_at = h['created_at'] || Time.now.iso8601
    c
  end
end

class App
  attr_reader :templates, :checklists

  def initialize
    @templates = []
    @checklists = []
    load
  end

  def load
    if File.exist?(TEMPLATES_FILE)
      data = JSON.parse(File.read(TEMPLATES_FILE))
      @templates = data.map { |t| Template.from_hash(t) }
    end
    if File.exist?(CHECKLISTS_FILE)
      data = JSON.parse(File.read(CHECKLISTS_FILE))
      @checklists = data.map { |c| Checklist.from_hash(c) }
    end
  end

  def save
    File.write(TEMPLATES_FILE, JSON.pretty_generate(@templates.map(&:to_hash)))
    File.write(CHECKLISTS_FILE, JSON.pretty_generate(@checklists.map(&:to_hash)))
  end

  def get_template(name)
    @templates.find { |t| t.name == name }
  end

  def get_checklist(id)
    @checklists.find { |c| c.id == id }
  end

  def template_create(name, description = '')
    if get_template(name)
      puts "Template '#{name}' already exists."
      return
    end
    @templates << Template.new(name, description)
    save
    puts "✅ Template '#{name}' created."
  end

  def template_add_item(name, description, priority = 'medium', category = '', notes = '')
    t = get_template(name)
    unless t
      puts "Template '#{name}' not found."
      return
    end
    t.items << Item.new(description, priority, category, notes)
    save
    puts "✅ Item added to '#{name}'."
  end

  def template_list
    if @templates.empty?
      puts "No templates."
      return
    end
    puts "\n📋 Templates:"
    @templates.each { |t| puts "  #{t.name} – #{t.items.size} items" }
  end

  def template_show(name)
    t = get_template(name)
    unless t
      puts "Template '#{name}' not found."
      return
    end
    puts "\n📋 Template: #{t.name}"
    puts "Description: #{t.description}" unless t.description.empty?
    puts "Items:"
    t.items.each_with_index do |item, i|
      print "  #{i+1}. [#{item.priority}] #{item.description}"
      print " (#{item.category})" unless item.category.empty?
      puts
    end
  end

  def checklist_generate(template_name, output = nil)
    t = get_template(template_name)
    unless t
      puts "Template '#{template_name}' not found."
      return
    end
    items = t.items.map do |item|
      Item.new(item.description, item.priority, item.category, item.notes)
    end
    c = Checklist.new(template_name, items)
    @checklists << c
    save
    puts "✅ Checklist generated (ID: #{c.id})"
    if output
      File.write(output, JSON.pretty_generate(c.to_hash))
      puts "   Exported to #{output}"
    end
  end

  def checklist_list
    if @checklists.empty?
      puts "No checklists."
      return
    end
    puts "\n📋 Checklists:"
    @checklists.each do |c|
      total = c.items.size
      done = c.items.count(&:completed)
      puts "  #{c.id} – #{c.template_name} (#{done}/#{total})"
    end
  end

  def checklist_show(id)
    c = get_checklist(id)
    unless c
      puts "Checklist '#{id}' not found."
      return
    end
    total = c.items.size
    done = c.items.count(&:completed)
    pct = total > 0 ? (done.to_f / total * 100).round(1) : 0
    puts "\n📋 Checklist (ID: #{c.id})"
    puts "Template: #{c.template_name}"
    puts "Progress: #{done}/#{total} (#{pct}%)"
    c.items.each_with_index do |item, i|
      status = item.completed ? '[X]' : '[ ]'
      print "  #{i+1}. #{status} #{item.description}"
      print " (#{item.category})" unless item.category.empty?
      puts
    end
  end

  def checklist_check(id, index)
    c = get_checklist(id)
    unless c
      puts "Checklist '#{id}' not found."
      return
    end
    if index < 1 || index > c.items.size
      puts "Invalid index. Must be 1..#{c.items.size}"
      return
    end
    item = c.items[index - 1]
    if item.completed
      puts "Item #{index} already completed."
    else
      item.completed = true
      save
      puts "✅ Item #{index} marked as completed."
    end
  end
end

options = {}
$command = ARGV.shift
if $command.nil?
  puts "Usage: checklist_generator.rb <command> [options]"
  exit 1
end

app = App.new

case $command
when "template"
  sub = ARGV.shift
  case sub
  when "create"
    name = ARGV.shift
    desc = ""
    if ARGV.include?("--description")
      idx = ARGV.index("--description")
      desc = ARGV[idx+1] if idx
    end
    app.template_create(name, desc)
  when "add-item"
    name = ARGV.shift
    desc = ARGV.shift
    priority = "medium"
    category = ""
    notes = ""
    for i in 0...ARGV.length
      if ARGV[i] == "--priority" && i+1 < ARGV.length
        priority = ARGV[i+1]
        i += 1
      elsif ARGV[i] == "--category" && i+1 < ARGV.length
        category = ARGV[i+1]
        i += 1
      elsif ARGV[i] == "--notes" && i+1 < ARGV.length
        notes = ARGV[i+1]
        i += 1
      end
    end
    app.template_add_item(name, desc, priority, category, notes)
  when "list"
    app.template_list
  when "show"
    name = ARGV.shift
    app.template_show(name)
  else
    puts "Unknown template subcommand"
  end
when "checklist"
  sub = ARGV.shift
  case sub
  when "generate"
    template_name = ARGV.shift
    output = nil
    if ARGV.include?("--output")
      idx = ARGV.index("--output")
      output = ARGV[idx+1] if idx
    end
    app.checklist_generate(template_name, output)
  when "list"
    app.checklist_list
  when "show"
    id = ARGV.shift
    app.checklist_show(id)
  when "check"
    id = ARGV.shift
    index = ARGV.shift.to_i
    app.checklist_check(id, index)
  else
    puts "Unknown checklist subcommand"
  end
else
  puts "Unknown command. Use template or checklist."
end

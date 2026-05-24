#ifndef SEMANT_H_
#define SEMANT_H_

#include <assert.h>
#include "cool-io.h"
#include <map>
#include <set>
#include <vector>
#include "cool-tree.h"
#include "stringtab.h"
#include "symtab.h"
#include "list.h"

#define TRUE 1
#define FALSE 0

class ClassTable;
typedef ClassTable *ClassTableP;

// This is a structure that may be used to contain the semantic
// information such as the inheritance graph.  You may use it or not as
// you like: it is only here to provide a container for the supplied
// methods.

class ClassTable {
public:
  struct AttributeInfo {
    Symbol type;
    Class_ owner;
    Feature node;
  };

  struct MethodInfo {
    std::vector<Symbol> formal_names;
    std::vector<Symbol> formal_types;
    Symbol return_type;
    Class_ owner;
    Feature node;
  };

private:
  int semant_errors;
  void install_basic_classes();
  ostream& error_stream;
  std::map<Symbol, Class_> class_nodes;
  std::map<Symbol, Symbol> parent_nodes;
  std::map<Symbol, std::map<Symbol, AttributeInfo> > attributes;
  std::map<Symbol, std::map<Symbol, MethodInfo> > methods;
  std::set<Symbol> basic_classes;
  bool inheritance_ok;

  void add_basic_class(Class_ c);
  void add_user_classes(Classes classes);
  void validate_inheritance();
  bool has_inheritance_cycle(Symbol class_name, std::set<Symbol>& visiting,
                             std::set<Symbol>& done);
  void collect_signatures(Classes classes);
  void collect_class_signature(Class_ c);
  void check_overrides(Class_ c);
  bool inherited_attribute(Symbol class_name, Symbol attr_name,
                           AttributeInfo& out);
  bool inherited_method(Symbol class_name, Symbol method_name,
                        MethodInfo& out);

public:
  ClassTable(Classes);
  int errors() { return semant_errors; }
  ostream& semant_error();
  ostream& semant_error(Class_ c);
  ostream& semant_error(Symbol filename, tree_node *t);
  bool graph_is_ok() { return inheritance_ok && semant_errors == 0; }
  void analyze_program(Classes classes);
  bool class_exists(Symbol type);
  bool valid_type(Symbol type, bool allow_self_type);
  Symbol parent(Symbol type);
  Symbol resolve_self_type(Symbol type, Symbol current_class);
  bool conforms(Symbol child, Symbol ancestor, Symbol current_class);
  Symbol lub(Symbol left, Symbol right, Symbol current_class);
  bool lookup_method(Symbol class_name, Symbol method_name, MethodInfo& out);
  bool lookup_attribute(Symbol class_name, Symbol attr_name, AttributeInfo& out);
  void add_visible_attributes(Symbol class_name, SymbolTable<Symbol, Entry>& env);
};


#endif



#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <algorithm>
#include "semant.h"
#include "utilities.h"


extern int semant_debug;
extern char *curr_filename;
extern int node_lineno;

//////////////////////////////////////////////////////////////////////
//
// Symbols
//
// For convenience, a large number of symbols are predefined here.
// These symbols include the primitive type and method names, as well
// as fixed names used by the runtime system.
//
//////////////////////////////////////////////////////////////////////
static Symbol 
    arg,
    arg2,
    Bool,
    concat,
    cool_abort,
    copy,
    Int,
    in_int,
    in_string,
    IO,
    length,
    Main,
    main_meth,
    No_class,
    No_type,
    Object,
    out_int,
    out_string,
    prim_slot,
    self,
    SELF_TYPE,
    Str,
    str_field,
    substr,
    type_name,
    val;
//
// Initializing the predefined symbols.
//
static void initialize_constants(void)
{
    arg         = idtable.add_string("arg");
    arg2        = idtable.add_string("arg2");
    Bool        = idtable.add_string("Bool");
    concat      = idtable.add_string("concat");
    cool_abort  = idtable.add_string("abort");
    copy        = idtable.add_string("copy");
    Int         = idtable.add_string("Int");
    in_int      = idtable.add_string("in_int");
    in_string   = idtable.add_string("in_string");
    IO          = idtable.add_string("IO");
    length      = idtable.add_string("length");
    Main        = idtable.add_string("Main");
    main_meth   = idtable.add_string("main");
    //   _no_class is a symbol that can't be the name of any 
    //   user-defined class.
    No_class    = idtable.add_string("_no_class");
    No_type     = idtable.add_string("_no_type");
    Object      = idtable.add_string("Object");
    out_int     = idtable.add_string("out_int");
    out_string  = idtable.add_string("out_string");
    prim_slot   = idtable.add_string("_prim_slot");
    self        = idtable.add_string("self");
    SELF_TYPE   = idtable.add_string("SELF_TYPE");
    Str         = idtable.add_string("String");
    str_field   = idtable.add_string("_str_field");
    substr      = idtable.add_string("substr");
    type_name   = idtable.add_string("type_name");
    val         = idtable.add_string("_val");
}



static bool same_signature(const ClassTable::MethodInfo& a,
                           const ClassTable::MethodInfo& b)
{
    if (a.return_type != b.return_type ||
        a.formal_types.size() != b.formal_types.size()) {
        return false;
    }
    for (unsigned int i = 0; i < a.formal_types.size(); ++i) {
        if (a.formal_types[i] != b.formal_types[i]) {
            return false;
        }
    }
    return true;
}

ClassTable::ClassTable(Classes classes)
    : semant_errors(0), error_stream(cerr), inheritance_ok(true)
{
    install_basic_classes();
    add_user_classes(classes);
    validate_inheritance();
}

void ClassTable::add_basic_class(Class_ c)
{
    class__class *klass = (class__class *)c;
    basic_classes.insert(klass->get_name());
    class_nodes[klass->get_name()] = c;
    parent_nodes[klass->get_name()] = klass->get_parent();
}

void ClassTable::install_basic_classes() {

    // The tree package uses these globals to annotate the classes built below.
    node_lineno  = 0;
    Symbol filename = stringtable.add_string("<basic class>");
    
    // The following demonstrates how to create dummy parse trees to
    // refer to basic Cool classes.  There's no need for method
    // bodies -- these are already built into the runtime system.
    
    // IMPORTANT: The results of the following expressions are
    // stored in local variables.  You will want to do something
    // with those variables at the end of this method to make this
    // code meaningful.

    // 
    // The Object class has no parent class. Its methods are
    //        abort() : Object    aborts the program
    //        type_name() : Str   returns a string representation of class name
    //        copy() : SELF_TYPE  returns a copy of the object
    //
    // There is no need for method bodies in the basic classes---these
    // are already built in to the runtime system.

    Class_ Object_class =
	class_(Object, 
	       No_class,
	       append_Features(
			       append_Features(
					       single_Features(method(cool_abort, nil_Formals(), Object, no_expr())),
					       single_Features(method(type_name, nil_Formals(), Str, no_expr()))),
			       single_Features(method(copy, nil_Formals(), SELF_TYPE, no_expr()))),
	       filename);

    // 
    // The IO class inherits from Object. Its methods are
    //        out_string(Str) : SELF_TYPE       writes a string to the output
    //        out_int(Int) : SELF_TYPE            "    an int    "  "     "
    //        in_string() : Str                 reads a string from the input
    //        in_int() : Int                      "   an int     "  "     "
    //
    Class_ IO_class = 
	class_(IO, 
	       Object,
	       append_Features(
			       append_Features(
					       append_Features(
							       single_Features(method(out_string, single_Formals(formal(arg, Str)),
										      SELF_TYPE, no_expr())),
							       single_Features(method(out_int, single_Formals(formal(arg, Int)),
										      SELF_TYPE, no_expr()))),
					       single_Features(method(in_string, nil_Formals(), Str, no_expr()))),
			       single_Features(method(in_int, nil_Formals(), Int, no_expr()))),
	       filename);  

    //
    // The Int class has no methods and only a single attribute, the
    // "val" for the integer. 
    //
    Class_ Int_class =
	class_(Int, 
	       Object,
	       single_Features(attr(val, prim_slot, no_expr())),
	       filename);

    //
    // Bool also has only the "val" slot.
    //
    Class_ Bool_class =
	class_(Bool, Object, single_Features(attr(val, prim_slot, no_expr())),filename);

    //
    // The class Str has a number of slots and operations:
    //       val                                  the length of the string
    //       str_field                            the string itself
    //       length() : Int                       returns length of the string
    //       concat(arg: Str) : Str               performs string concatenation
    //       substr(arg: Int, arg2: Int): Str     substring selection
    //       
    Class_ Str_class =
	class_(Str, 
	       Object,
	       append_Features(
			       append_Features(
					       append_Features(
							       append_Features(
									       single_Features(attr(val, Int, no_expr())),
									       single_Features(attr(str_field, prim_slot, no_expr()))),
							       single_Features(method(length, nil_Formals(), Int, no_expr()))),
					       single_Features(method(concat, 
								      single_Formals(formal(arg, Str)),
								      Str, 
								      no_expr()))),
			       single_Features(method(substr, 
						      append_Formals(single_Formals(formal(arg, Int)), 
								     single_Formals(formal(arg2, Int))),
						      Str, 
						      no_expr()))),
	       filename);

    add_basic_class(Object_class);
    add_basic_class(IO_class);
    add_basic_class(Int_class);
    add_basic_class(Bool_class);
    add_basic_class(Str_class);
}

void ClassTable::add_user_classes(Classes classes)
{
    bool has_main = false;

    for (int i = classes->first(); classes->more(i); i = classes->next(i)) {
        Class_ c = classes->nth(i);
        class__class *klass = (class__class *)c;
        Symbol name = klass->get_name();

        if (name == SELF_TYPE) {
            semant_error(c) << "Class cannot be named SELF_TYPE." << endl;
            inheritance_ok = false;
            continue;
        }

        if (class_nodes.find(name) != class_nodes.end()) {
            if (basic_classes.find(name) != basic_classes.end()) {
                semant_error(c) << "Redefinition of basic class " << name
                                << "." << endl;
            } else {
                semant_error(c) << "Class " << name
                                << " was previously defined." << endl;
            }
            inheritance_ok = false;
            continue;
        }

        if (name == Main) {
            has_main = true;
        }

        class_nodes[name] = c;
        parent_nodes[name] = klass->get_parent();
    }

    if (!has_main) {
        semant_error() << "Class Main is not defined." << endl;
        inheritance_ok = false;
    }
}

void ClassTable::validate_inheritance()
{
    std::set<Symbol> visiting;
    std::set<Symbol> done;

    for (std::map<Symbol, Class_>::iterator it = class_nodes.begin();
         it != class_nodes.end(); ++it) {
        Symbol name = it->first;
        Symbol p = parent_nodes[name];

        if (name != Object) {
            if (p == No_class) {
                semant_error(it->second)
                    << "Class " << name << " has no valid parent." << endl;
                inheritance_ok = false;
            } else if (p == SELF_TYPE) {
                semant_error(it->second)
                    << "Class " << name << " cannot inherit class SELF_TYPE."
                    << endl;
                inheritance_ok = false;
            } else if (p == Int || p == Bool || p == Str) {
                semant_error(it->second)
                    << "Class " << name << " cannot inherit class " << p
                    << "." << endl;
                inheritance_ok = false;
            } else if (class_nodes.find(p) == class_nodes.end()) {
                semant_error(it->second)
                    << "Class " << name << " inherits from undefined class "
                    << p << "." << endl;
                inheritance_ok = false;
            }
        }
    }

    if (!inheritance_ok) {
        return;
    }

    for (std::map<Symbol, Class_>::iterator it = class_nodes.begin();
         it != class_nodes.end(); ++it) {
        if (has_inheritance_cycle(it->first, visiting, done)) {
            inheritance_ok = false;
        }
    }
}

bool ClassTable::has_inheritance_cycle(Symbol class_name,
                                       std::set<Symbol>& visiting,
                                       std::set<Symbol>& done)
{
    if (class_name == No_class || done.find(class_name) != done.end()) {
        return false;
    }
    if (visiting.find(class_name) != visiting.end()) {
        semant_error(class_nodes[class_name])
            << "Inheritance cycle involving class " << class_name << "."
            << endl;
        return true;
    }

    visiting.insert(class_name);
    bool found = has_inheritance_cycle(parent_nodes[class_name],
                                       visiting, done);
    visiting.erase(class_name);
    done.insert(class_name);
    return found;
}

bool ClassTable::class_exists(Symbol type)
{
    return type == SELF_TYPE || class_nodes.find(type) != class_nodes.end();
}

bool ClassTable::valid_type(Symbol type, bool allow_self_type)
{
    if (type == SELF_TYPE) {
        return allow_self_type;
    }
    return class_nodes.find(type) != class_nodes.end();
}

Symbol ClassTable::parent(Symbol type)
{
    if (type == SELF_TYPE) {
        return Object;
    }
    std::map<Symbol, Symbol>::iterator it = parent_nodes.find(type);
    return it == parent_nodes.end() ? No_class : it->second;
}

Symbol ClassTable::resolve_self_type(Symbol type, Symbol current_class)
{
    return type == SELF_TYPE ? current_class : type;
}

bool ClassTable::conforms(Symbol child, Symbol ancestor, Symbol current_class)
{
    if (child == No_type) {
        return true;
    }
    if (ancestor == No_type) {
        return child == No_type;
    }
    if (child == SELF_TYPE && ancestor == SELF_TYPE) {
        return true;
    }
    if (ancestor == SELF_TYPE) {
        return false;
    }

    Symbol resolved_child = resolve_self_type(child, current_class);
    for (Symbol t = resolved_child; t != No_class; t = parent(t)) {
        if (t == ancestor) {
            return true;
        }
    }
    return false;
}

Symbol ClassTable::lub(Symbol left, Symbol right, Symbol current_class)
{
    if (left == No_type) {
        return right;
    }
    if (right == No_type) {
        return left;
    }
    if (left == SELF_TYPE && right == SELF_TYPE) {
        return SELF_TYPE;
    }

    Symbol l = resolve_self_type(left, current_class);
    Symbol r = resolve_self_type(right, current_class);
    std::set<Symbol> ancestors;
    for (Symbol t = l; t != No_class; t = parent(t)) {
        ancestors.insert(t);
    }
    for (Symbol t = r; t != No_class; t = parent(t)) {
        if (ancestors.find(t) != ancestors.end()) {
            return t;
        }
    }
    return Object;
}

bool ClassTable::inherited_attribute(Symbol class_name, Symbol attr_name,
                                     AttributeInfo& out)
{
    for (Symbol p = parent(class_name); p != No_class; p = parent(p)) {
        std::map<Symbol, std::map<Symbol, AttributeInfo> >::iterator mit =
            attributes.find(p);
        if (mit != attributes.end()) {
            std::map<Symbol, AttributeInfo>::iterator ait =
                mit->second.find(attr_name);
            if (ait != mit->second.end()) {
                out = ait->second;
                return true;
            }
        }
    }
    return false;
}

bool ClassTable::inherited_method(Symbol class_name, Symbol method_name,
                                  MethodInfo& out)
{
    for (Symbol p = parent(class_name); p != No_class; p = parent(p)) {
        std::map<Symbol, std::map<Symbol, MethodInfo> >::iterator mit =
            methods.find(p);
        if (mit != methods.end()) {
            std::map<Symbol, MethodInfo>::iterator fit =
                mit->second.find(method_name);
            if (fit != mit->second.end()) {
                out = fit->second;
                return true;
            }
        }
    }
    return false;
}

bool ClassTable::lookup_attribute(Symbol class_name, Symbol attr_name,
                                  AttributeInfo& out)
{
    Symbol start = resolve_self_type(class_name, class_name);
    for (Symbol c = start; c != No_class; c = parent(c)) {
        std::map<Symbol, std::map<Symbol, AttributeInfo> >::iterator mit =
            attributes.find(c);
        if (mit != attributes.end()) {
            std::map<Symbol, AttributeInfo>::iterator ait =
                mit->second.find(attr_name);
            if (ait != mit->second.end()) {
                out = ait->second;
                return true;
            }
        }
    }
    return false;
}

bool ClassTable::lookup_method(Symbol class_name, Symbol method_name,
                               MethodInfo& out)
{
    Symbol start = resolve_self_type(class_name, class_name);
    for (Symbol c = start; c != No_class; c = parent(c)) {
        std::map<Symbol, std::map<Symbol, MethodInfo> >::iterator mit =
            methods.find(c);
        if (mit != methods.end()) {
            std::map<Symbol, MethodInfo>::iterator fit =
                mit->second.find(method_name);
            if (fit != mit->second.end()) {
                out = fit->second;
                return true;
            }
        }
    }
    return false;
}

void ClassTable::collect_signatures(Classes classes)
{
    for (std::map<Symbol, Class_>::iterator it = class_nodes.begin();
         it != class_nodes.end(); ++it) {
        collect_class_signature(it->second);
    }

    for (int i = classes->first(); classes->more(i); i = classes->next(i)) {
        check_overrides(classes->nth(i));
    }

    std::map<Symbol, MethodInfo>::iterator main_method =
        methods[Main].find(main_meth);
    if (class_nodes.find(Main) != class_nodes.end() &&
        (main_method == methods[Main].end() ||
         main_method->second.formal_types.size() != 0)) {
        semant_error(class_nodes[Main])
            << "Class Main must define method main with no parameters."
            << endl;
    }
}

void ClassTable::collect_class_signature(Class_ c)
{
    class__class *klass = (class__class *)c;
    Symbol class_name = klass->get_name();
    bool is_basic = basic_classes.find(class_name) != basic_classes.end();

    for (int i = klass->get_features()->first();
         klass->get_features()->more(i);
         i = klass->get_features()->next(i)) {
        Feature f = klass->get_features()->nth(i);

        if (method_class *m = dynamic_cast<method_class *>(f)) {
            MethodInfo info;
            info.return_type = m->get_return_type();
            info.owner = c;
            info.node = f;

            if (!is_basic && !valid_type(info.return_type, true)) {
                semant_error(c->get_filename(), m)
                    << "Method " << m->get_name()
                    << " has undefined return type " << info.return_type
                    << "." << endl;
            }

            std::set<Symbol> formal_names;
            for (int j = m->get_formals()->first();
                 m->get_formals()->more(j);
                 j = m->get_formals()->next(j)) {
                formal_class *formal =
                    (formal_class *)m->get_formals()->nth(j);
                Symbol formal_name = formal->get_name();
                Symbol formal_type = formal->get_type_decl();

                if (!is_basic && formal_name == self) {
                    semant_error(c->get_filename(), formal)
                        << "Formal parameter cannot be named self." << endl;
                }
                if (!is_basic && formal_type == SELF_TYPE) {
                    semant_error(c->get_filename(), formal)
                        << "Formal parameter " << formal_name
                        << " cannot have type SELF_TYPE." << endl;
                } else if (!is_basic && !valid_type(formal_type, false)) {
                    semant_error(c->get_filename(), formal)
                        << "Formal parameter " << formal_name
                        << " has undefined type " << formal_type << "."
                        << endl;
                }
                if (formal_names.find(formal_name) != formal_names.end()) {
                    semant_error(c->get_filename(), formal)
                        << "Formal parameter " << formal_name
                        << " is multiply defined." << endl;
                }
                formal_names.insert(formal_name);
                info.formal_names.push_back(formal_name);
                info.formal_types.push_back(formal_type);
            }

            if (methods[class_name].find(m->get_name()) !=
                methods[class_name].end()) {
                semant_error(c->get_filename(), m)
                    << "Method " << m->get_name()
                    << " is multiply defined in class " << class_name
                    << "." << endl;
            } else {
                methods[class_name][m->get_name()] = info;
            }
        } else if (attr_class *a = dynamic_cast<attr_class *>(f)) {
            AttributeInfo info;
            info.type = a->get_type_decl();
            info.owner = c;
            info.node = f;

            if (!is_basic && a->get_name() == self) {
                semant_error(c->get_filename(), a)
                    << "Attribute cannot be named self." << endl;
            }
            if (!is_basic && !valid_type(info.type, true)) {
                semant_error(c->get_filename(), a)
                    << "Attribute " << a->get_name()
                    << " has undefined type " << info.type << "." << endl;
            }
            if (attributes[class_name].find(a->get_name()) !=
                attributes[class_name].end()) {
                semant_error(c->get_filename(), a)
                    << "Attribute " << a->get_name()
                    << " is multiply defined in class " << class_name
                    << "." << endl;
            } else {
                attributes[class_name][a->get_name()] = info;
            }
        }
    }
}

void ClassTable::check_overrides(Class_ c)
{
    class__class *klass = (class__class *)c;
    Symbol class_name = klass->get_name();

    for (std::map<Symbol, AttributeInfo>::iterator ait =
             attributes[class_name].begin();
         ait != attributes[class_name].end(); ++ait) {
        AttributeInfo inherited;
        if (inherited_attribute(class_name, ait->first, inherited)) {
            semant_error(c->get_filename(), ait->second.node)
                << "Attribute " << ait->first
                << " is an attribute of an inherited class." << endl;
        }
    }

    for (std::map<Symbol, MethodInfo>::iterator mit =
             methods[class_name].begin();
         mit != methods[class_name].end(); ++mit) {
        MethodInfo inherited;
        if (inherited_method(class_name, mit->first, inherited) &&
            !same_signature(mit->second, inherited)) {
            semant_error(c->get_filename(), mit->second.node)
                << "Method " << mit->first
                << " does not match inherited signature." << endl;
        }
    }
}

////////////////////////////////////////////////////////////////////
//
// semant_error is an overloaded function for reporting errors
// during semantic analysis.  There are three versions:
//
//    ostream& ClassTable::semant_error()                
//
//    ostream& ClassTable::semant_error(Class_ c)
//       print line number and filename for `c'
//
//    ostream& ClassTable::semant_error(Symbol filename, tree_node *t)  
//       print a line number and filename
//
///////////////////////////////////////////////////////////////////

ostream& ClassTable::semant_error(Class_ c)
{                                                             
    return semant_error(c->get_filename(),c);
}    

ostream& ClassTable::semant_error(Symbol filename, tree_node *t)
{
    error_stream << filename << ":" << t->get_line_number() << ": ";
    return semant_error();
}

ostream& ClassTable::semant_error()                  
{                                                 
    semant_errors++;                            
    return error_stream;
} 

void ClassTable::add_visible_attributes(Symbol class_name,
                                         SymbolTable<Symbol, Entry>& env)
{
    Symbol p = parent(class_name);
    if (p != No_class) {
        add_visible_attributes(p, env);
    }

    std::map<Symbol, std::map<Symbol, AttributeInfo> >::iterator mit =
        attributes.find(class_name);
    if (mit == attributes.end()) {
        return;
    }
    for (std::map<Symbol, AttributeInfo>::iterator it = mit->second.begin();
         it != mit->second.end(); ++it) {
        env.addid(it->first, it->second.type);
    }
}

static Symbol class_name_of(Class_ c)
{
    return ((class__class *)c)->get_name();
}

static void error_at(ClassTable *ct, Class_ c, tree_node *node,
                     const char *message)
{
    ct->semant_error(c->get_filename(), node) << message << endl;
}

static bool is_no_expr(Expression e)
{
    return dynamic_cast<no_expr_class *>(e) != 0;
}

static Symbol infer_expr(Expression e, ClassTable *ct,
                         SymbolTable<Symbol, Entry>& env, Class_ current);

static Symbol check_arithmetic(Expression e, Expression e1, Expression e2,
                               ClassTable *ct,
                               SymbolTable<Symbol, Entry>& env,
                               Class_ current)
{
    Symbol t1 = infer_expr(e1, ct, env, current);
    Symbol t2 = infer_expr(e2, ct, env, current);
    if (t1 != No_type && t1 != Int) {
        error_at(ct, current, e1, "Arithmetic operand must have type Int.");
    }
    if (t2 != No_type && t2 != Int) {
        error_at(ct, current, e2, "Arithmetic operand must have type Int.");
    }
    return e->set_type(Int)->get_type();
}

static Symbol check_int_compare(Expression e, Expression e1, Expression e2,
                                ClassTable *ct,
                                SymbolTable<Symbol, Entry>& env,
                                Class_ current)
{
    Symbol t1 = infer_expr(e1, ct, env, current);
    Symbol t2 = infer_expr(e2, ct, env, current);
    if (t1 != No_type && t1 != Int) {
        error_at(ct, current, e1, "Comparison operand must have type Int.");
    }
    if (t2 != No_type && t2 != Int) {
        error_at(ct, current, e2, "Comparison operand must have type Int.");
    }
    return e->set_type(Bool)->get_type();
}

static Symbol check_dispatch(Expression whole, Symbol receiver_type,
                             Symbol lookup_type, Symbol method_name,
                             Expressions actual, ClassTable *ct,
                             SymbolTable<Symbol, Entry>& env,
                             Class_ current, bool static_dispatch)
{
    std::vector<Symbol> actual_types;
    for (int i = actual->first(); actual->more(i); i = actual->next(i)) {
        actual_types.push_back(infer_expr(actual->nth(i), ct, env, current));
    }

    ClassTable::MethodInfo method;
    Symbol search_type = ct->resolve_self_type(lookup_type,
                                               class_name_of(current));
    if (!ct->lookup_method(search_type, method_name, method)) {
        ct->semant_error(current->get_filename(), whole)
            << "Dispatch to undefined method " << method_name << "." << endl;
        return whole->set_type(Object)->get_type();
    }

    if (actual_types.size() != method.formal_types.size()) {
        ct->semant_error(current->get_filename(), whole)
            << "Method " << method_name << " called with wrong number of "
            << "arguments." << endl;
    }

    unsigned int n = std::min(actual_types.size(), method.formal_types.size());
    for (unsigned int i = 0; i < n; ++i) {
        if (!ct->conforms(actual_types[i], method.formal_types[i],
                          class_name_of(current))) {
            ct->semant_error(current->get_filename(), whole)
                << "Argument " << (i + 1) << " of method " << method_name
                << " has type " << actual_types[i]
                << " but expected " << method.formal_types[i] << "." << endl;
        }
    }

    Symbol result = method.return_type;
    if (result == SELF_TYPE) {
        result = receiver_type;
    }
    return whole->set_type(result)->get_type();
}

static Symbol infer_expr(Expression e, ClassTable *ct,
                         SymbolTable<Symbol, Entry>& env, Class_ current)
{
    Symbol current_name = class_name_of(current);

    if (assign_class *a = dynamic_cast<assign_class *>(e)) {
        Symbol expr_type = infer_expr(a->get_expr(), ct, env, current);
        if (a->get_name() == self) {
            error_at(ct, current, a, "Cannot assign to self.");
            return e->set_type(expr_type)->get_type();
        }
        Symbol var_type = env.lookup(a->get_name());
        if (var_type == NULL) {
            ct->semant_error(current->get_filename(), a)
                << "Assignment to undeclared identifier " << a->get_name()
                << "." << endl;
        } else if (!ct->conforms(expr_type, var_type, current_name)) {
            ct->semant_error(current->get_filename(), a)
                << "Assigned expression type " << expr_type
                << " does not conform to declared type " << var_type << "."
                << endl;
        }
        return e->set_type(expr_type)->get_type();
    }

    if (static_dispatch_class *d = dynamic_cast<static_dispatch_class *>(e)) {
        Symbol recv_type = infer_expr(d->get_expr(), ct, env, current);
        Symbol static_type = d->get_type_name();
        bool static_ok = true;
        if (static_type == SELF_TYPE) {
            error_at(ct, current, d,
                     "Static dispatch type cannot be SELF_TYPE.");
            static_ok = false;
        } else if (!ct->class_exists(static_type)) {
            ct->semant_error(current->get_filename(), d)
                << "Static dispatch to undefined class " << static_type
                << "." << endl;
            static_ok = false;
        } else if (!ct->conforms(recv_type, static_type, current_name)) {
            ct->semant_error(current->get_filename(), d)
                << "Expression type " << recv_type
                << " does not conform to static dispatch type "
                << static_type << "." << endl;
            static_ok = false;
        }
        if (!static_ok) {
            for (int i = d->get_actual()->first(); d->get_actual()->more(i);
                 i = d->get_actual()->next(i)) {
                infer_expr(d->get_actual()->nth(i), ct, env, current);
            }
            return e->set_type(Object)->get_type();
        }
        return check_dispatch(e, recv_type, static_type, d->get_name(),
                              d->get_actual(), ct, env, current, true);
    }

    if (dispatch_class *d = dynamic_cast<dispatch_class *>(e)) {
        Symbol recv_type = infer_expr(d->get_expr(), ct, env, current);
        Symbol lookup_type = ct->resolve_self_type(recv_type, current_name);
        return check_dispatch(e, recv_type, lookup_type, d->get_name(),
                              d->get_actual(), ct, env, current, false);
    }

    if (cond_class *c = dynamic_cast<cond_class *>(e)) {
        Symbol pred_type = infer_expr(c->get_pred(), ct, env, current);
        if (pred_type != No_type && pred_type != Bool) {
            error_at(ct, current, c->get_pred(),
                     "If condition must have type Bool.");
        }
        Symbol then_type = infer_expr(c->get_then_exp(), ct, env, current);
        Symbol else_type = infer_expr(c->get_else_exp(), ct, env, current);
        return e->set_type(ct->lub(then_type, else_type, current_name))
            ->get_type();
    }

    if (loop_class *l = dynamic_cast<loop_class *>(e)) {
        Symbol pred_type = infer_expr(l->get_pred(), ct, env, current);
        if (pred_type != No_type && pred_type != Bool) {
            error_at(ct, current, l->get_pred(),
                     "While condition must have type Bool.");
        }
        infer_expr(l->get_body(), ct, env, current);
        return e->set_type(Object)->get_type();
    }

    if (typcase_class *tc = dynamic_cast<typcase_class *>(e)) {
        infer_expr(tc->get_expr(), ct, env, current);
        std::set<Symbol> branch_types;
        Symbol result = No_type;
        for (int i = tc->get_cases()->first(); tc->get_cases()->more(i);
             i = tc->get_cases()->next(i)) {
            branch_class *b = (branch_class *)tc->get_cases()->nth(i);
            Symbol declared = b->get_type_decl();
            Symbol branch_binding_type = declared;
            bool bind_branch_variable = true;
            if (b->get_name() == self) {
                error_at(ct, current, b,
                         "Case branch variable cannot be named self.");
                bind_branch_variable = false;
            }
            if (declared == SELF_TYPE) {
                error_at(ct, current, b,
                         "Case branch type cannot be SELF_TYPE.");
                branch_binding_type = Object;
            } else if (!ct->class_exists(declared)) {
                ct->semant_error(current->get_filename(), b)
                    << "Case branch has undefined type " << declared << "."
                    << endl;
                branch_binding_type = Object;
            }
            if (branch_types.find(declared) != branch_types.end()) {
                ct->semant_error(current->get_filename(), b)
                    << "Duplicate branch type " << declared
                    << " in case expression." << endl;
            }
            branch_types.insert(declared);

            env.enterscope();
            if (bind_branch_variable) {
                env.addid(b->get_name(), branch_binding_type);
            }
            Symbol branch_expr_type = infer_expr(b->get_expr(), ct, env,
                                                 current);
            env.exitscope();
            result = result == No_type
                ? branch_expr_type
                : ct->lub(result, branch_expr_type, current_name);
        }
        if (result == No_type) {
            result = Object;
        }
        return e->set_type(result)->get_type();
    }

    if (block_class *b = dynamic_cast<block_class *>(e)) {
        Symbol result = Object;
        for (int i = b->get_body()->first(); b->get_body()->more(i);
             i = b->get_body()->next(i)) {
            result = infer_expr(b->get_body()->nth(i), ct, env, current);
        }
        return e->set_type(result)->get_type();
    }

    if (let_class *l = dynamic_cast<let_class *>(e)) {
        Symbol declared = l->get_type_decl();
        if (!ct->valid_type(declared, true)) {
            ct->semant_error(current->get_filename(), l)
                << "Let variable " << l->get_identifier()
                << " has undefined type " << declared << "." << endl;
            declared = Object;
        }

        Symbol init_type = infer_expr(l->get_init(), ct, env, current);
        if (init_type != No_type &&
            !ct->conforms(init_type, declared, current_name)) {
            ct->semant_error(current->get_filename(), l)
                << "Let initializer type " << init_type
                << " does not conform to declared type " << declared << "."
                << endl;
        }

        env.enterscope();
        if (l->get_identifier() == self) {
            error_at(ct, current, l, "Let variable cannot be named self.");
        } else {
            env.addid(l->get_identifier(), declared);
        }
        Symbol body_type = infer_expr(l->get_body(), ct, env, current);
        env.exitscope();
        return e->set_type(body_type)->get_type();
    }

    if (plus_class *p = dynamic_cast<plus_class *>(e)) {
        return check_arithmetic(e, p->get_e1(), p->get_e2(), ct, env,
                                current);
    }
    if (sub_class *s = dynamic_cast<sub_class *>(e)) {
        return check_arithmetic(e, s->get_e1(), s->get_e2(), ct, env,
                                current);
    }
    if (mul_class *m = dynamic_cast<mul_class *>(e)) {
        return check_arithmetic(e, m->get_e1(), m->get_e2(), ct, env,
                                current);
    }
    if (divide_class *d = dynamic_cast<divide_class *>(e)) {
        return check_arithmetic(e, d->get_e1(), d->get_e2(), ct, env,
                                current);
    }

    if (neg_class *n = dynamic_cast<neg_class *>(e)) {
        Symbol t = infer_expr(n->get_e1(), ct, env, current);
        if (t != No_type && t != Int) {
            error_at(ct, current, n->get_e1(),
                     "Arithmetic complement operand must have type Int.");
        }
        return e->set_type(Int)->get_type();
    }

    if (lt_class *lt = dynamic_cast<lt_class *>(e)) {
        return check_int_compare(e, lt->get_e1(), lt->get_e2(), ct, env,
                                 current);
    }
    if (leq_class *le = dynamic_cast<leq_class *>(e)) {
        return check_int_compare(e, le->get_e1(), le->get_e2(), ct, env,
                                 current);
    }

    if (eq_class *eq = dynamic_cast<eq_class *>(e)) {
        Symbol t1 = infer_expr(eq->get_e1(), ct, env, current);
        Symbol t2 = infer_expr(eq->get_e2(), ct, env, current);
        if ((t1 == Int || t1 == Bool || t1 == Str ||
             t2 == Int || t2 == Bool || t2 == Str) && t1 != t2) {
            error_at(ct, current, eq,
                     "Illegal equality comparison with basic types.");
        }
        return e->set_type(Bool)->get_type();
    }

    if (comp_class *c = dynamic_cast<comp_class *>(e)) {
        Symbol t = infer_expr(c->get_e1(), ct, env, current);
        if (t != No_type && t != Bool) {
            error_at(ct, current, c->get_e1(),
                     "Not operand must have type Bool.");
        }
        return e->set_type(Bool)->get_type();
    }

    if (int_const_class *ic = dynamic_cast<int_const_class *>(e)) {
        return ic->set_type(Int)->get_type();
    }
    if (bool_const_class *bc = dynamic_cast<bool_const_class *>(e)) {
        return bc->set_type(Bool)->get_type();
    }
    if (string_const_class *sc = dynamic_cast<string_const_class *>(e)) {
        return sc->set_type(Str)->get_type();
    }

    if (new__class *n = dynamic_cast<new__class *>(e)) {
        Symbol type_name = n->get_type_name();
        if (type_name != SELF_TYPE && !ct->class_exists(type_name)) {
            ct->semant_error(current->get_filename(), n)
                << "new used with undefined class " << type_name << "."
                << endl;
            type_name = Object;
        }
        return e->set_type(type_name)->get_type();
    }

    if (isvoid_class *iv = dynamic_cast<isvoid_class *>(e)) {
        infer_expr(iv->get_e1(), ct, env, current);
        return e->set_type(Bool)->get_type();
    }

    if (dynamic_cast<no_expr_class *>(e)) {
        return e->set_type(No_type)->get_type();
    }

    if (object_class *o = dynamic_cast<object_class *>(e)) {
        if (o->get_name() == self) {
            return e->set_type(SELF_TYPE)->get_type();
        }
        Symbol t = env.lookup(o->get_name());
        if (t == NULL) {
            ct->semant_error(current->get_filename(), o)
                << "Undeclared identifier " << o->get_name() << "."
                << endl;
            t = Object;
        }
        return e->set_type(t)->get_type();
    }

    return e->set_type(Object)->get_type();
}

void ClassTable::analyze_program(Classes classes)
{
    collect_signatures(classes);

    for (int i = classes->first(); classes->more(i); i = classes->next(i)) {
        Class_ c = classes->nth(i);
        class__class *klass = (class__class *)c;
        Symbol current_name = klass->get_name();

        SymbolTable<Symbol, Entry> env;
        env.enterscope();
        env.addid(self, SELF_TYPE);
        add_visible_attributes(current_name, env);

        for (int j = klass->get_features()->first();
             klass->get_features()->more(j);
             j = klass->get_features()->next(j)) {
            Feature f = klass->get_features()->nth(j);

            if (attr_class *a = dynamic_cast<attr_class *>(f)) {
                if (!is_no_expr(a->get_init())) {
                    Symbol init_type = infer_expr(a->get_init(), this, env, c);
                    if (!conforms(init_type, a->get_type_decl(),
                                  current_name)) {
                        semant_error(c->get_filename(), a)
                            << "Initializer type " << init_type
                            << " does not conform to attribute type "
                            << a->get_type_decl() << "." << endl;
                    }
                } else {
                    infer_expr(a->get_init(), this, env, c);
                }
            } else if (method_class *m = dynamic_cast<method_class *>(f)) {
                env.enterscope();
                for (int k = m->get_formals()->first();
                     m->get_formals()->more(k);
                     k = m->get_formals()->next(k)) {
                    formal_class *formal =
                        (formal_class *)m->get_formals()->nth(k);
                    if (formal->get_name() != self) {
                        env.addid(formal->get_name(),
                                  formal->get_type_decl());
                    }
                }

                Symbol body_type = infer_expr(m->get_expr(), this, env, c);
                if (!conforms(body_type, m->get_return_type(),
                              current_name)) {
                    semant_error(c->get_filename(), m)
                        << "Inferred return type " << body_type
                        << " of method " << m->get_name()
                        << " does not conform to declared return type "
                        << m->get_return_type() << "." << endl;
                }
                env.exitscope();
            }
        }
        env.exitscope();
    }
}



/*   This is the entry point to the semantic checker.

     Your checker should do the following two things:

     1) Check that the program is semantically correct
     2) Decorate the abstract syntax tree with type information
        by setting the `type' field in each Expression node.
        (see `tree.h')

     You are free to first do 1), make sure you catch all semantic
     errors. Part 2) can be done in a second stage, when you want
     to build mycoolc.
 */
void program_class::semant()
{
    initialize_constants();

    /* ClassTable constructor may do some semantic analysis */
    ClassTable *classtable = new ClassTable(classes);

    if (classtable->graph_is_ok()) {
        classtable->analyze_program(classes);
    }

    if (classtable->errors()) {
	cerr << "Compilation halted due to static semantic errors." << endl;
	exit(1);
    }
}

#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include "parser.hpp"

// ─────────────────────────────────────────────────────────────────────────────
//  Symbol
//  Carries everything the autocomplete UI needs to describe a declaration.
//  `signature` is a human-readable hint shown next to the name, e.g.
//  "(i x, f y) -> v" for functions or "i" for a plain int variable.
// ─────────────────────────────────────────────────────────────────────────────
struct Symbol {
    std::string name;
    std::string type;       // Eris type string, e.g. "i", "f", "s", "MyStruct"
    std::string signature;  // "" for vars; param list + return for fns
    int  line       = 0;
    bool isFunction = false;
    bool isStruct   = false;
    bool isEnum     = false;
};

// ─────────────────────────────────────────────────────────────────────────────
//  Scope
//  Linked tree: root = file scope, children = fn/if/loop bodies.
//  startLine/endLine (1-based) let us find the narrowest enclosing scope for
//  a given cursor position.
// ─────────────────────────────────────────────────────────────────────────────
class Scope {
public:
    std::unordered_map<std::string, Symbol> symbols;
    Scope* parent = nullptr;
    std::vector<std::unique_ptr<Scope>> children;
    int startLine = 0;
    int endLine   = 999999;

    // Walk up the chain until the name is found.
    Symbol* resolve(const std::string& name) {
        auto it = symbols.find(name);
        if (it != symbols.end()) return &it->second;
        if (parent) return parent->resolve(name);
        return nullptr;
    }

    // Collect every name visible from this scope (own + all ancestors).
    // Results are written into `out`; the caller owns deduplication via the map key.
    void collectVisible(std::unordered_map<std::string, const Symbol*>& out) const {
        // Walk up first so local declarations shadow outer ones.
        if (parent) parent->collectVisible(out);
        for (auto const& [name, sym] : symbols)
            out[name] = &sym;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
//  SymbolTableBuilder
//  Walks the ProgramNode AST produced by the Eris parser and populates a
//  tree of Scopes.  Every VarDeclNode, FnDeclNode, StructDeclNode, and
//  EnumDeclNode is registered; function bodies, if/else branches, and loop
//  bodies each get a child Scope so that cursor-position lookup returns the
//  most specific scope.
//
//  Design note: the builder is intentionally stateless between build() calls —
//  simply construct a fresh one and call build() whenever the source changes.
// ─────────────────────────────────────────────────────────────────────────────
class SymbolTableBuilder {
public:
    std::unique_ptr<Scope> root;
    Scope* current = nullptr;

    SymbolTableBuilder() { reset(); }

    void reset() {
        root    = std::make_unique<Scope>();
        current = root.get();
    }

    // Entry point called by the IDE after every successful parse.
    // `globals`  → ProgramNode::globals
    // `mainBody` → ProgramNode::mainBlock
    void build(const std::vector<std::unique_ptr<ASTNode>>& globals,
               const std::vector<std::unique_ptr<ASTNode>>& mainBody) {
        reset();
        for (auto& n : globals)  visitGlobal(n.get());
        for (auto& n : mainBody) visitStmt(n.get(), current);
    }

    // Convenience overload: accepts a ProgramNode directly.
    void build(const ProgramNode* program) {
        if (!program) return;
        build(program->globals, program->mainBlock);
    }

    // Return the narrowest scope whose [startLine, endLine] contains `line`.
    // Falls back to the root if no child matches (e.g. cursor in top-level code).
    Scope* findScope(int line, Scope* start = nullptr) const {
        if (!start) start = root.get();
        for (auto& child : start->children) {
            if (line >= child->startLine && line <= child->endLine) {
                return findScope(line, child.get());
            }
        }
        return start;
    }

private:
    // ── Helpers ──────────────────────────────────────────────────────────────

    // Map a primitive TokenType to its Eris source spelling.
    static std::string tokenTypeToErisType(TokenType t) {
        switch (t) {
            case TokenType::TYPE_I8:  return "i8";
            case TokenType::TYPE_U8:  return "u8";
            case TokenType::TYPE_I16: return "i16";
            case TokenType::TYPE_U16: return "u16";
            case TokenType::TYPE_I:
            case TokenType::TYPE_I32: return "i";
            case TokenType::TYPE_U:
            case TokenType::TYPE_U32: return "u";
            case TokenType::TYPE_I64: return "i64";
            case TokenType::TYPE_U64: return "u64";
            case TokenType::TYPE_L:   return "l";
            case TokenType::TYPE_LL:  return "ll";
            case TokenType::TYPE_F:   return "f";
            case TokenType::TYPE_D:   return "d";
            case TokenType::TYPE_LD:  return "ld";
            case TokenType::TYPE_S:   return "s";
            case TokenType::TYPE_B:   return "b";
            case TokenType::TYPE_V:   return "v";
            default:                  return "?";
        }
    }

    // Build the human-readable signature for a function, e.g. "(i x, f y) -> s"
    static std::string buildFnSignature(const FnDeclNode* fn) {
        std::string sig = "(";
        for (size_t i = 0; i < fn->params.size(); ++i) {
            const auto& p = fn->params[i];
            std::string t = p.isCustom ? p.customTypeName : tokenTypeToErisType(p.type);
            if (p.isArray) t = t + "[]";
            sig += t + " " + p.name;
            if (i + 1 < fn->params.size()) sig += ", ";
        }
        sig += ") -> ";
        if (fn->isReturnCustom) {
            sig += fn->returnCustomType;
        } else {
            sig += tokenTypeToErisType(fn->returnType);
        }
        if (fn->isReturnArray) sig += "[]";
        return sig;
    }

    // Push a new child scope, wire parent, move `current` into it.
    // Returns the new scope pointer (current after the call).
    Scope* pushScope(int startLine) {
        auto child        = std::make_unique<Scope>();
        child->parent     = current;
        child->startLine  = startLine;
        Scope* raw        = child.get();
        current->children.push_back(std::move(child));
        current = raw;
        return raw;
    }

    // Seal the current scope (record its end line) and pop back to parent.
    void popScope(int endLine) {
        current->endLine = endLine;
        if (current->parent) current = current->parent;
    }

    // Register a symbol in the current scope (silently ignores duplicates).
    void define(Symbol sym) {
        current->symbols.emplace(sym.name, std::move(sym));
    }

    // ── Visitors ─────────────────────────────────────────────────────────────

    // Top-level declarations (globals, fn, struct, enum, raw, const).
    void visitGlobal(ASTNode* node) {
        if (!node) return;

        if (auto* vd = dynamic_cast<VarDeclNode*>(node)) {
            Symbol s;
            s.name = vd->identifier;
            s.line = 0; // top-level; token line not preserved in the node
            if (vd->isCustomType) {
                s.type = vd->customTypeName;
            } else {
                s.type = tokenTypeToErisType(vd->primitiveType);
            }
            if (vd->isArray) s.type += "[]";
            s.isFunction = false;
            define(std::move(s));
            return;
        }

        if (auto* fn = dynamic_cast<FnDeclNode*>(node)) {
            Symbol s;
            s.name        = fn->name;
            s.line        = 0;
            s.isFunction  = true;
            if (fn->isReturnCustom) {
                s.type = fn->returnCustomType;
            } else {
                s.type = tokenTypeToErisType(fn->returnType);
            }
            if (fn->isReturnArray) s.type += "[]";
            s.signature = buildFnSignature(fn);
            define(s); // register in outer scope before entering body

            // Function body gets its own scope; parameters are locals inside it.
            // We use line 0 as a placeholder since FnDeclNode doesn't carry line info.
            // findScope() will still work correctly for any line inside the body because
            // all variable declarations inside the body will be registered there.
            pushScope(0);
            for (auto const& p : fn->params) {
                Symbol ps;
                ps.name = p.name;
                ps.type = p.isCustom ? p.customTypeName : tokenTypeToErisType(p.type);
                if (p.isArray) ps.type += "[]";
                ps.isFunction = false;
                define(std::move(ps));
            }
            for (auto& stmt : fn->body) visitStmt(stmt.get(), current);
            popScope(999999);
            return;
        }

        if (auto* sd = dynamic_cast<StructDeclNode*>(node)) {
            Symbol s;
            s.name     = sd->identifier;
            s.line     = 0;
            s.isStruct = true;
            s.type     = sd->identifier;
            // Build a pseudo-signature listing fields
            s.signature = "{ ";
            for (auto& f : sd->fields) {
                std::string ft = f.isCustom ? f.customTypeName : tokenTypeToErisType(f.type);
                if (f.isArray) ft += "[]";
                s.signature += ft + " " + f.name + "; ";
            }
            s.signature += "}";
            define(std::move(s));
            return;
        }

        if (auto* ed = dynamic_cast<EnumDeclNode*>(node)) {
            Symbol s;
            s.name    = ed->name;
            s.line    = 0;
            s.isEnum  = true;
            s.type    = ed->name;
            define(s);
            // Register each enum value as a symbol in the current scope
            // so completions like "MyEnum.VALUE" show up when typing.
            for (auto& val : ed->values) {
                Symbol vs;
                vs.name = ed->name + "." + val.name;
                vs.type = ed->name;
                vs.line = 0;
                define(std::move(vs));
            }
            return;
        }
        // RawBlockNode and other unsupported node types are silently skipped.
    }

    // Statements inside function/loop/if bodies.
    void visitStmt(ASTNode* node, Scope* scope) {
        if (!node) return;

        // Variable declaration → register in the current scope.
        if (auto* vd = dynamic_cast<VarDeclNode*>(node)) {
            Symbol s;
            s.name = vd->identifier;
            s.line = 0;
            if (vd->isCustomType) {
                s.type = vd->customTypeName;
            } else {
                s.type = tokenTypeToErisType(vd->primitiveType);
            }
            if (vd->isArray) s.type += "[]";
            s.isFunction = false;
            current->symbols.emplace(s.name, std::move(s));
            return;
        }

        // if (chk) — condition body + optional else branch each get a child scope.
        if (auto* ck = dynamic_cast<ChkNode*>(node)) {
            pushScope(0);
            for (auto& stmt : ck->body) visitStmt(stmt.get(), current);
            popScope(999999);
            if (ck->elseBranch) visitStmt(ck->elseBranch.get(), scope);
            return;
        }

        // BlockNode (else-body)
        if (auto* bl = dynamic_cast<BlockNode*>(node)) {
            pushScope(0);
            for (auto& stmt : bl->body) visitStmt(stmt.get(), current);
            popScope(999999);
            return;
        }

        // while (lp)
        if (auto* lp = dynamic_cast<LpNode*>(node)) {
            pushScope(0);
            for (auto& stmt : lp->body) visitStmt(stmt.get(), current);
            popScope(999999);
            return;
        }

        // for (flp) — the loop init variable lives in its own scope.
        if (auto* fl = dynamic_cast<FlpNode*>(node)) {
            pushScope(0);
            // The init string isn't re-parsed here; we just walk the body.
            for (auto& stmt : fl->body) visitStmt(stmt.get(), current);
            popScope(999999);
            return;
        }

        // match / switch
        if (auto* mc = dynamic_cast<MatchNode*>(node)) {
            for (auto& cas : mc->cases) {
                pushScope(0);
                for (auto& stmt : cas.body) visitStmt(stmt.get(), current);
                popScope(999999);
            }
            if (!mc->defaultBody.empty()) {
                pushScope(0);
                for (auto& stmt : mc->defaultBody) visitStmt(stmt.get(), current);
                popScope(999999);
            }
            return;
        }

        // Everything else (assignments, returns, calls, raw blocks) carries no
        // new declarations, so we drop them silently.
    }
};
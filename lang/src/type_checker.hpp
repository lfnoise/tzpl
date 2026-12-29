// Tzopilotl
// Copyright (C) 2026 James McCartney
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

//
//  type_checker.hpp
//  lang
//
//  Source-to-sink type checker
//

#ifndef type_checker_hpp
#define type_checker_hpp

#include <optional>
#include "ast.hpp"
#include "compiler.hpp"
#include "type_system.hpp"
#include <unordered_map>
#include <vector>
#include <deque>
#include <functional>
#include <set>
#include <string_view>

namespace ts {

// Forward declarations for module system
class ModuleCompiler;
struct ModuleInfo;

// Forward declaration for built-in function pointer type
class Callable;
// CFun is the runtime function pointer type — always takes VM& (not Compiler&)
using CFun = void (*)(VM&, u16 resultReg, u16 argc, u16 argBase);

// Variable info in scope
struct VarInfo {
    Type* type;
    bool isMutable;
    bool isGlobal;       // stored in globals table
    u32  globalIndex;    // index if global
    LambdaExprNode* deferredLambda = nullptr;  // Set when var holds an untyped lambda awaiting inference
    ASTNode* deferredDecl = nullptr;           // The declaration node to update after deferred inference
    // Set by lookupVar when a nested lambda captures this mutable `var` across
    // a lambda boundary. Codegen uses the corresponding VarDeclNode flag
    // (set when this becomes true) to allocate the slot as an open upvalue.
    bool isCapturedMutably = false;
    // Back-pointer to the declaring AST node (if any). Lets the capture
    // detection in lookupVar mark the declaration as captured-by-closure
    // without losing track of which `var` introduced this VarInfo.
    VarDeclNode* varDeclNode = nullptr;
    // Module provenance for import re-export control.
    // sourceModulePath non-empty = imported from another module.
    // reExported = true if brought in via `export import`; only such imports are re-exported.
    std::string sourceModulePath;
    bool reExported = false;
};

// Callback for built-in template functions: resolves concrete types from argument types.
// Returns true if the resolver can handle these argTypes.
// On success, fills outParamTypes, outReturnType, and outCfun.
using BuiltinTemplateResolver = bool (*)(Compiler& compiler,
    const std::vector<Type*>& argTypes,
    std::vector<Type*>& outParamTypes,
    Type*& outReturnType,
    CFun& outCfun);

// Extended resolver that also receives explicit call-site type args
// (f<T>(x), CallExpr_::resolvedTypeArgs; empty when none were written).
// Lets a builtin derive its return type from T (e.g. deserialize<T>).
using BuiltinTemplateResolverEx = bool (*)(Compiler& compiler,
    const std::vector<Type*>& argTypes,
    const std::vector<Type*>& typeArgs,
    std::vector<Type*>& outParamTypes,
    Type*& outReturnType,
    CFun& outCfun);

// Function info
struct FuncInfo {
    Type* returnType;
    std::vector<Type*> paramTypes;
    u32 globalIndex;     // CodeBlock stored as global
    bool bodyChecked = false;   // true after inference pass has checked body
    bool inferring = false;     // true while actively inferring return type (cycle detection)
    FnDeclNode* declNode = nullptr; // AST node for demand-driven inference of _ return types
    bool isBuiltin = false;     // true for primitive built-in functions (e.g. math)
    bool isForeign = false;     // true for host-registered foreign functions
    // True for an `async fn`. Its external return type is Future<T> AND calling
    // it drives a coroutine (op_async_call) -- distinct from a NORMAL function
    // that merely returns a Future<T> value (an ordinary op_call). Only async
    // fns get isAsyncCall marking.
    bool isAsync = false;
    // Phase 4g.6: true if this builtin reads inline-composite args directly as
    // multi-word slots out of vm.reg(...), so the codegen should skip the
    // box-at-builtin-boundary that emitArgPlacementForCall performs for legacy
    // builtins. Default false until each builtin is migrated. Mirrors the per-
    // expression flag on CallExpr_ / BinaryOpExpr / UnaryOpExpr.
    bool acceptsInlineArgs = false;

    // Template function support
    bool isTemplate = false;
    std::vector<std::string> typeParams;          // ["T", "U"] for templates
    std::unordered_map<std::string, Type*> monoBindings;  // non-empty for monomorphized instances

    // Built-in template support (no AST node needed)
    BuiltinTemplateResolver builtinTemplate = nullptr;
    BuiltinTemplateResolverEx builtinTemplateEx = nullptr;  // type-arg-aware variant

    // Variadic function support
    bool isVariadic = false;
    int fixedParamCount = -1;  // number of non-variadic params (-1 = not variadic)
    bool builtinVariadicPacked = false; // true for monomorphized variadic builtins (args were packed)

    // Default argument support
    int numDefaults = 0;           // number of params with defaults
    int minArity = -1;             // min argc (-1 = no defaults)
    FuncInfo* canonicalFunc = nullptr; // for partial-arity entries, points to full-arity entry

    // RT safety: safe to call from a real-time VM. Default true for user-defined fns
    // (the type checker transitively prevents them from calling non-RT-safe functions).
    bool rtSafe = true;

    // RT-only: callable ONLY when compiling for an RT-restricted (silo) target --
    // the function needs silo context (gCurrentSilo) that never exists on the NRT
    // VM. Mirror of !rtSafe; enforced by checkRTSafety.
    bool rtOnly = false;

    // Source module for imported template functions (needed for body re-checking)
    struct ModuleInfo* sourceModule = nullptr;
    // Canonical path of the source module. Stable across re-compilations of
    // the same module file (the ModuleInfo* may be replaced; the path is not).
    // Used by checkImportDecl to remove stale overload entries from a previous
    // compilation of the same module before appending the new ones.
    std::string sourceModulePath;
    // True if this overload was brought in via `export import` and should be
    // re-exported from the importing module. Meaningful only when
    // sourceModulePath is non-empty (i.e. an imported overload).
    bool reExported = false;
};

// Recursively scan a function or lambda body for any ReturnStmt. Pure AST
// shape -- does not descend into nested function declarations or lambda
// bodies, whose returns target their own enclosing function. Defined in
// type_checker_decls.cpp; shared by the declared-return-type checks for
// `fn` declarations and lambda expressions.
bool bodyHasReturnStmt(ASTNode* node);

class TypeChecker {
public:
    TypeChecker(Compiler& compiler, ModuleCompiler* mc = nullptr);

    // Type-check a program, annotating AST nodes with resolved types
    void check(Program& program);

    // Type-check a REPL input (incremental: preserves state across calls)
    void checkREPLInput(Program& program);
    // Undo the global bindings the last checkREPLInput declared, after that
    // input failed to compile: it never ran, so a binding it left behind
    // would read an unset slot (0, nil, or a null lambda that crashes when
    // called). Restores a redefined name's previous binding. Imported names
    // stay, since a failed input's imports are still installed.
    void rollbackREPLGlobals();

    // Set the source file path (for module resolution and error reporting)
    void setSourceFilePath(const std::string& path) { sourceFilePath_ = path; }
    void setSourceText(const std::string& src) { sourceText_ = src; }
    // rtRestricted_ is captured from the compiler's current target at
    // construction. A persistent checker (IncrementalCompiler) is built before
    // its target is made current, so it must set this explicitly from the
    // target it will actually compile for -- otherwise silo (RT) code is
    // checked as non-RT and its non-RT-safe calls slip through.
    void setRTRestricted(bool on) { rtRestricted_ = on; }

    // Error access
    void clearErrors() { errors_.clear(); }
    const std::vector<CompileError>& errors() const { return errors_; }
    bool hasErrors() const { return !errors_.empty(); }

    // Access function table (for codegen to look up globals)
    const std::unordered_map<std::string, std::deque<FuncInfo>>& functions() const { return functions_; }

    // True if at least one non-builtin overload of `name` exists. Gates the
    // user-defined indexing rewrites (at/put!) so a builtin of the same name
    // (e.g. map put!) doesn't enable them on its own.
    bool hasUserFunction(std::string const& name) const {
        auto it = functions_.find(name);
        if (it == functions_.end()) return false;
        for (auto const& fi : it->second)
            if (!fi.isBuiltin) return true;
        return false;
    }
    const std::unordered_map<std::string, VarInfo>& globalVars() const { return globalVars_; }

    // Access dynamic variable registry (delegated to Compiler)
    using DynVarInfo = Compiler::DynVarInfo;
    const std::unordered_map<std::string, DynVarInfo>& dynamicVars() const { return compiler_.dynamicVars(); }
    u32 numDynVars() const { return compiler_.numDynVars(); }

    // Access struct and enum type registries
    const std::unordered_map<std::string, StructType*>& structTypes() const { return structTypes_; }
    const std::unordered_map<std::string, EnumType*>& enumTypes() const { return enumTypes_; }

    // Access template struct/enum registries (for module export)
    const std::unordered_map<std::string, StructDeclNode*>& templateStructs() const { return templateStructs_; }
    const std::unordered_map<std::string, UnionDeclNode*>& templateEnums() const { return templateEnums_; }

    // Access type alias registries (for module export)
    const std::unordered_map<std::string, Type*>& typeAliases() const { return typeAliases_; }
    const std::unordered_map<std::string, TypeAliasDeclNode*>& templateTypeAliases() const { return templateTypeAliases_; }

    // Constraint system types (public for module export/import)
    struct ConstraintPattern {
        enum Kind { ConcreteType, ConstraintRef, Parameterized };
        Kind kind;
        Type* type = nullptr;              // ConcreteType: exact match
        std::string constraintName;        // ConstraintRef: check recursively

        enum class Ctor { Array, List, Map, Set, Ref, Range, Coroutine, Tuple, Function, Template };
        Ctor ctor;                                  // Parameterized: type constructor
        std::string templateName;                   // Template: original template name
        std::vector<ConstraintPattern> args;        // Parameterized: sub-patterns
    };

    struct ConstraintInfo {
        std::string name;
        std::vector<std::string> typeParams;   // e.g. ["T"]

        // Union items: patterns joined by | (types, constraint refs, parameterized)
        std::vector<ConstraintPattern> patterns;

        // Structural: required function signatures
        struct ReqFn {
            std::string name;
            std::vector<TypeExprPtr*> paramTypeExprs;  // pointers into the AST
            TypeExprPtr* returnTypeExpr;
        };
        std::vector<ReqFn> requiredFns;

        // Composition: names of constituent constraints joined by &
        struct ComponentRef {
            std::string name;
            std::vector<TypeExprPtr*> typeArgExprs;  // pointers into the AST
        };
        std::vector<ComponentRef> components;

        ConstraintDeclNode* declNode = nullptr;
    };

    // Constraint registry access (for module export)
    const std::unordered_map<std::string, ConstraintInfo>& constraints() const { return constraints_; }

    // Re-export status for imported non-function types (for module export)
    const std::unordered_map<std::string, bool>& importedTypeReExport() const { return importedTypeReExport_; }

    // Whole-module imports that were marked for re-export via `export math;`.
    // Each pair is (local alias, source module). Consumed by module_compiler
    // when building the export table.
    const std::vector<std::pair<std::string, ModuleInfo*>>& reExportedModuleAliases() const {
        return reExportedModuleAliases_;
    }

    // Module system access
    const std::unordered_map<std::string, ModuleInfo*>& importedModules() const { return importedModules_; }
    const std::vector<ModuleInfo*>& allImportedModules() const { return allImportedModules_; }

    // Template function support
    const std::vector<FuncInfo*>& monoInstances() const { return monoInstances_; }
    size_t monoInstancesWatermark() const { return monoInstancesWatermark_; }
    void snapshotMonoInstances() { monoInstancesWatermark_ = monoInstances_.size(); }
    void recheckTemplateBody(FnDeclNode* decl, FuncInfo* fi,
                             const std::unordered_map<std::string, Type*>& bindings);

    // RAII guard: temporarily merges an imported module's internal scope for template body re-checking
    struct ImportedModuleScopeGuard {
        TypeChecker& tc;
        std::vector<std::pair<std::string, size_t>> addedFunctions;  // name → original size
        // Types, aliases and constraints the module's scope put in place: name,
        // and the caller's entry it hid (none when the caller had none).
        std::vector<std::pair<std::string, std::optional<StructType*>>> replacedStructs;
        std::vector<std::pair<std::string, std::optional<EnumType*>>> replacedEnums;
        std::vector<std::pair<std::string, std::optional<Type*>>> replacedAliases;
        std::vector<std::pair<std::string, std::optional<ConstraintInfo>>> replacedConstraints;
        // Globals the module's scope put in place: name, and the caller's
        // entry it hid (none when the caller had no global of that name).
        std::vector<std::pair<std::string, std::optional<VarInfo>>> replacedGlobals;
        std::string savedSourceFilePath;
        std::string savedSourceText;

        // typesOnly: just the types, aliases and constraints -- what matching a
        // template's parameters against a call needs -- not functions or globals.
        ImportedModuleScopeGuard(TypeChecker& tc, ModuleInfo* mod, bool typesOnly = false);
        ~ImportedModuleScopeGuard();
    };
    // Checks a module-level function's body on demand -- a template
    // instantiated, or a return type inferred, at its first call, which may
    // be inside another function, loop or lambda. The body must see only its
    // own scopes: the caller's locals would otherwise resolve names in it (a
    // caller's parameter `chans` turned `sh chans` into a call of an Int), its
    // loops would admit a stray `break`, and its lambda would record the
    // body's variables as captures. Hides all three until destroyed.
    struct CallerScopeIsolation {
        TypeChecker& tc;
        std::vector<std::unordered_map<std::string, VarInfo>> scopes;
        int lambdaBoundary;
        std::vector<LambdaExprNode::CapturedVar>* captures;
        int loopDepth;
        explicit CallerScopeIsolation(TypeChecker& t)
            : tc(t), scopes(std::move(t.scopes_)), lambdaBoundary(t.lambdaBoundary_),
              captures(t.currentCaptures_), loopDepth(t.loopDepth_) {
            t.scopes_.clear();
            t.lambdaBoundary_ = -1;
            t.currentCaptures_ = nullptr;
            t.loopDepth_ = 0;
        }
        ~CallerScopeIsolation() {
            tc.scopes_ = std::move(scopes);
            tc.lambdaBoundary_ = lambdaBoundary;
            tc.currentCaptures_ = captures;
            tc.loopDepth_ = loopDepth;
        }
        CallerScopeIsolation(CallerScopeIsolation const&) = delete;
        CallerScopeIsolation& operator=(CallerScopeIsolation const&) = delete;
    };
    void recheckTemplateLambdaBody(LambdaExprNode* expr, LambdaType* lambdaType,
                                   TemplateLambdaType* tmplType);

private:
    Compiler& compiler_;
    ModuleCompiler* moduleCompiler_ = nullptr;
    std::string sourceFilePath_;
    std::string sourceText_;
    bool builtinsRegistered_ = false;

    // Module system: whole-module imports (alias -> ModuleInfo*)
    std::unordered_map<std::string, ModuleInfo*> importedModules_;
    // All imported modules (for codegen to emit init calls)
    std::vector<ModuleInfo*> allImportedModules_;
    std::vector<CompileError> errors_;

    // Scope stack (local variables)
    std::vector<std::unordered_map<std::string, VarInfo>> scopes_;
    // Type names two wildcard imports define differently: the later import
    // used to win silently ("declared to return 'Shape' but body yields
    // 'Shape'"). Naming one is an error until a local declaration or an
    // explicit import settles it.
    std::unordered_map<std::string, std::string> importedTypeModule_;    // name -> defining module
    std::unordered_map<std::string, std::string> ambiguousImportedTypes_; // name -> "a' and 'b"
    void noteWildcardImportedType(std::string const& name, Type* type, std::string const& module);
    static std::string importPathString(std::vector<std::string> const& path) {
        std::string out;
        for (auto const& p : path) { if (!out.empty()) out += '.'; out += p; }
        return out;
    }
    // An error (and true) when `name` is an ambiguous imported type.
    bool reportAmbiguousType(std::string const& name, SourceRange loc);

    // Global variables
    std::unordered_map<std::string, VarInfo> globalVars_;
    std::unordered_map<std::string, VarInfo> replGlobalsSnapshot_;  // globalVars_ before the current REPL input

    // Function table (supports overloading: multiple FuncInfos per name)
    std::unordered_map<std::string, std::deque<FuncInfo>> functions_;

    // Synthetic std module (built from builtins, registered as importedModules_["std"])
    std::unique_ptr<ModuleInfo> stdModuleInfo_;

    // Struct type registry
    std::unordered_map<std::string, StructType*> structTypes_;

    // Enum type registry
    std::unordered_map<std::string, EnumType*> enumTypes_;

    // Existential type registry: one interned `some C` type per constraint name,
    // so type identity (pointer comparison) holds within a compilation.
    std::unordered_map<std::string, ExistentialType*> existentialTypes_;

    // Template struct/enum declarations (unresolved)
    std::unordered_map<std::string, StructDeclNode*> templateStructs_;
    std::unordered_map<std::string, UnionDeclNode*> templateEnums_;

    // Current function return type (for checking return statements)
    Type* currentReturnType_ = nullptr;

    // Loop nesting depth (for break/continue validation)
    int loopDepth_ = 0;

    // Coroutine body tracking
    bool inCoroutineBody_ = false;
    Type* currentYieldType_ = nullptr;

    // Async-fn body tracking (analogous to coroutine tracking). Inside an
    // async fn, `await` suspends cooperatively; outside, it blocks-and-pumps.
    bool inAsyncBody_ = false;
    Type* currentAsyncValueType_ = nullptr;

    // Return type inference state
    bool inferringReturnType_ = false;   // true when inferring return type from body
    Type* inferredReturnType_ = nullptr; // collected from return statements during inference

    // Lambda capture tracking
    int lambdaBoundary_ = -1;  // scope index marking lambda boundary (-1 = not in lambda)
    std::vector<LambdaExprNode::CapturedVar>* currentCaptures_ = nullptr;

    // Template function support
    std::unordered_map<std::string, Type*> typeParamBindings_;

    struct MonoKey {
        std::string name;
        std::vector<Type*> typeArgs;
        void* templateDecl = nullptr;  // disambiguate overloads with same name+typeArgs
        bool operator==(const MonoKey& other) const {
            return name == other.name && typeArgs == other.typeArgs
                && templateDecl == other.templateDecl;
        }
    };
    struct MonoKeyHash {
        size_t operator()(const MonoKey& k) const {
            size_t h = std::hash<std::string>{}(k.name);
            for (Type* t : k.typeArgs) {
                h ^= std::hash<void*>{}(t) + 0x9e3779b9 + (h << 6) + (h >> 2);
            }
            h ^= std::hash<void*>{}(k.templateDecl) + 0x9e3779b9 + (h << 6) + (h >> 2);
            return h;
        }
    };
    std::unordered_map<MonoKey, FuncInfo*, MonoKeyHash> monoCache_;
    std::vector<FuncInfo*> monoInstances_;
    size_t monoInstancesWatermark_ = 0;  // index of first new mono instance for current REPL eval
    std::vector<std::unique_ptr<FuncInfo>> monoStorage_;  // owns mono FuncInfos for pointer stability

    // Template struct/enum monomorphization caches
    std::unordered_map<MonoKey, StructType*, MonoKeyHash> monoStructCache_;
    std::unordered_map<MonoKey, EnumType*, MonoKeyHash> monoEnumCache_;

    // Reverse maps: monomorphized type -> template origin (for constraint pattern matching)
    struct MonoOrigin {
        std::string templateName;
        std::vector<Type*> typeArgs;
    };
    std::unordered_map<Type*, MonoOrigin> monoOrigin_;

    // In-progress (texpr, concrete) pairs for unifyTypeExpr's structural
    // template walk -- breaks the cycle on self-recursive template types.
    std::vector<std::pair<TypeExpr*, Type*>> unifyInProgress_;

    // Concrete type aliases (resolved)
    std::unordered_map<std::string, Type*> typeAliases_;

    // Generic type alias declarations (unresolved, like templateStructs_)
    std::unordered_map<std::string, TypeAliasDeclNode*> templateTypeAliases_;

    // Generic type alias resolution cache (like monoStructCache_)
    std::unordered_map<MonoKey, Type*, MonoKeyHash> monoAliasCache_;

    // RT safety enforcement
    bool rtRestricted_ = false;  // Set from compiler_.isRTRestricted() in constructor

    // rtOnly taint tracking (non-RT targets only). While checking inside a
    // function body (depth > 0), a resolved call to an rtOnly function taints
    // the enclosing function instead of erroring -- DEFINING a silo-only
    // wrapper (e.g. audio_engine.x spawn) is legal in any module; the error
    // fires when top-level non-RT code CALLS it. The taint is written to the
    // function's FuncInfo when its body check completes, and nested checks
    // (lambdas, local fns, on-demand inference) accumulate into the outermost.
    int  fnBodyDepth_ = 0;
    bool bodySawRTOnly_ = false;
    // Symmetric to bodySawRTOnly_ but for the RT-restricted direction: a
    // function body that calls a non-RT-safe function is not itself an error
    // when compiling for a silo VM -- it just makes the enclosing function
    // non-RT-safe, so importing a module full of NRT wrappers (audio_engine's
    // loadSampleBank, say) into a silo is fine; only an actual RT-reachable
    // call to such a wrapper is rejected. Applied ONLY to imported dependency
    // modules (isDependencyModule_): the primary silo unit's own code still
    // errors on a non-RT-safe call, since its top-level functions are the RT
    // entry points the runtime dispatches (spawn/siloStart) and are never
    // reached through a statically-checked call site.
    bool bodySawUnsafe_ = false;

    // True when this checker is compiling an imported dependency module rather
    // than the primary translation unit (set by ModuleCompiler::compileModule).
    bool isDependencyModule_ = false;
public:
    void setDependencyModule(bool on) { isDependencyModule_ = on; }
private:
    bool checkRTSafety(const FuncInfo* func, const std::string& name, SourceRange loc);

    // Synthetic Option<T> template declaration (built-in, not from source)
    std::unique_ptr<UnionDeclNode> syntheticOptionDecl_;

    // Constraint registry
    std::unordered_map<std::string, ConstraintInfo> constraints_;

    // Module provenance for non-function, non-variable types (structs, enums,
    // template structs/enums, type aliases, template type aliases, constraints).
    // Maps name -> reExported flag for symbols that entered scope via `import`.
    // - name present, value false: imported by plain `import`; must NOT be re-exported
    // - name present, value true: imported by `export import`; MUST be re-exported
    // - name absent: locally defined (or not declared) — export per the usual rules
    // Entries are erased when a local declaration registers the same name, so
    // local decls always win over imports for the purpose of building exports.
    std::unordered_map<std::string, bool> importedTypeReExport_;

    // Whole-module imports written as `export math;` — the alias is to be
    // re-exported so that importers of this module can also use `math.foo`.
    // Populated by checkImportDecl; consumed by module_compiler.cpp.
    std::vector<std::pair<std::string, ModuleInfo*>> reExportedModuleAliases_;

    // Recursion guard for constraint checking
    std::set<std::pair<Type*, std::string>> constraintCheckStack_;

    // Scope management
    void pushScope();
    void popScope();
    void declareVar(const std::string& name, Type* type, bool isMutable);
    VarInfo* lookupVar(const std::string& name);

    // Desugar constraint-as-param-type: fn foo(a C) => fn foo<__T0: C>(a __T0)
    void desugarConstraintParams(FnDeclNode* decl);

    // Check nodes
    void checkNode(ASTNode* node);
    void checkBlock(BlockStmt* block);
    void checkImportDecl(ImportDeclNode* decl);
    // Register an imported constraint, erroring on a cross-module name clash.
    // Diamond re-imports of one constraint share a declNode and are allowed;
    // two distinct declarations of the same name are a hard error.
    void mergeImportedConstraint(std::string const& localName,
                                 ConstraintInfo const& cinfo,
                                 SourceRange loc, bool isReExport);
    void checkLetDecl(LetDeclNode* decl);
    void checkVarDecl(VarDeclNode* decl);
    void checkConstDecl(ConstDeclNode* decl);
    void checkFnDecl(FnDeclNode* decl);
    void checkStructDecl(StructDeclNode* decl);
    void checkUnionDecl(UnionDeclNode* decl);
    void checkIfStmt(IfStmtNode* stmt);
    void checkWhileStmt(WhileStmtNode* stmt);
    void checkForStmt(ForStmtNode* stmt);
    void checkSwitchStmt(SwitchStmtNode* stmt);
    void checkReturnStmt(ReturnStmtNode* stmt);
    void checkBreakStmt(BreakStmtNode* stmt);
    void checkContinueStmt(ContinueStmtNode* stmt);
    void checkAssignStmt(AssignStmtNode* stmt);
    void checkIndexAssignStmt(IndexAssignStmtNode* stmt);
    void checkExprStmt(ExprStmtNode* stmt);

    // Pattern checking (validates and introduces bindings)
    void checkPattern(Pattern* pat, Type* subjectType, bool isMutable = false, bool inMatch = false);
    void checkTupleElements(TuplePattern* tp, TupleType* ttype, bool isMutable, bool inMatch);

    // Infer expression types (returns resolved type)
    Type* inferExpr(Expr* expr, Type* expectedType = nullptr);
    Type* inferBinaryOp(BinaryOpExpr* expr);
    Type* inferUnaryOp(UnaryOpExpr* expr);
    Type* inferTryExpr(TryExprNode* expr);
    Type* inferCall(CallExpr_* expr);

    // Extracted helpers for inferCall (Steps 1-7)
    Type* finalizeResolvedCall(CallExpr_* expr, FuncInfo* func,
                               const std::string& name,
                               const std::vector<Type*>& argTypes);
    FuncInfo* tryImplicitAutoMap(const std::string& name,
                                 const std::vector<Type*>& argTypes,
                                 CallExpr_* expr,
                                 bool& isAutoMapped, bool& hasListArg, bool& hasPVecArg);
    FuncInfo* tryImplicitAutoMapInner(const std::string& name,
                                      const std::vector<Type*>& unwrappedTypes,
                                      const std::vector<AutoMapArg>& explicitAutoMap,
                                      CallExpr_* expr);
    Type* computeAutoMapReturnType(Type* scalarReturn,
                                    const std::vector<AutoMapArg>& autoMapArgs,
                                    const std::vector<AutoMapArg>& innerAutoMapArgs,
                                    bool hasCartesian, int maxCartesianIndex,
                                    bool anyListArg, bool anyPVecArg = false);
    Type* tryInferEnumConstruct(CallExpr_* expr, FieldExpr_* fe, IdentifierExpr* ident);
    Type* tryInferTupleStructConstruct(CallExpr_* expr, IdentifierExpr* ident);
    // Detect implicit/explicit-@ auto-mapping on a (already-resolved) struct
    // literal's fields against the concrete struct type `stype`. Sets
    // lit->autoMapFields and returns the (possibly array-wrapped) result type.
    // Shared by the concrete and template struct-literal construction paths.
    Type* detectStructLiteralAutoMap(StructLiteralExpr* lit, StructType* stype);
    Type* tryInferVariableCall(CallExpr_* expr, IdentifierExpr* ident);
    Type* inferIndirectCall(CallExpr_* expr);
    // Explicit `@` on a lambda-value call: records each arg's mapping in
    // `autoMap` and replaces mapped entries of `argTypes` with their element
    // types. Returns false (after reporting) if a mapped arg isn't a collection.
    bool unwrapExplicitAutoMapArgs(CallExpr_* expr, std::vector<Type*>& argTypes,
                                   std::vector<AutoMapArg>& autoMap,
                                   bool& anyList, bool& anyPVec);
    // Cartesian `@1`/`@2` mapping iterates Array and persistent-vector args
    // by index, one level per dimension. A List arg, or an `@@` depth mixed
    // in, is not supported: report it and return true. `locs[i]` is where
    // `autoMap[i]`'s argument or operand sits.
    bool rejectUnsupportedCartesian(std::vector<AutoMapArg> const& autoMap,
                                    std::vector<SourceRange> const& locs);
    bool rejectUnsupportedCartesian(CallExpr_* expr, std::vector<AutoMapArg> const& autoMap);
    // Wrap a per-element result type in the collection the mapping produces.
    Type* wrapAutoMapResult(Type* retType, std::vector<AutoMapArg> const& autoMap,
                            bool anyList, bool anyPVec);
    // Call of a template lambda value: instantiate it at the argument types --
    // the element types for args under an explicit `@` -- and map the call.
    Type* inferTemplateLambdaCall(CallExpr_* expr, TemplateLambdaType* tmplLambda);

    Type* inferIdentifier(IdentifierExpr* expr);
    Type* inferLambdaExpr(LambdaExprNode* expr);
    Type* inferTemplateLambdaExpr(LambdaExprNode* expr);
    LambdaType* monomorphizeTemplateLambda(TemplateLambdaType* tmplType,
                                            const std::vector<Type*>& argTypes,
                                            SourceRange loc);
    void discoverCaptures(LambdaExprNode* expr);

    // Validate a function/lambda body against an EXPLICITLY declared return
    // type: the body must either yield an assignable trailing value or return
    // one. `what` names the construct in the diagnostic ("Function 'foo'",
    // "Lambda"). bodyReturnType is the type the BODY must produce -- for async
    // that is T, not Future<T>; coroutines yield instead of returning and pass
    // nullptr. A null or Void bodyReturnType checks nothing.
    void checkDeclaredReturnType(ASTNode* body, Type* bodyReturnType,
                                 std::string const& what, SourceRange loc);

    // Return type inference helpers
    Type* getBlockTrailingType(ASTNode* node);
    Type* getNodeTrailingType(ASTNode* node);
    void inferFunctionReturnType(FnDeclNode* fn, FuncInfo* fi, bool isLocal = false);

    // Resolve a type expression AST node to a Type*
    Type* resolveTypeExpr(TypeExpr* typeExpr);

    // Resolve a parameter's type, inferring from default expression if no type annotation
    Type* resolveParamType(FnParam& param);

    // Resolve all parameter types, with preceding params in scope for default inference
    std::vector<Type*> resolveAllParamTypes(std::vector<FnParam>& params);

    // Built-in function registration
    void registerBuiltins();

    // Overload resolution
    FuncInfo* resolveOverload(const std::string& name, const std::vector<Type*>& argTypes, SourceRange loc);
    FuncInfo* tryResolveOverload(const std::string& name, const std::vector<Type*>& argTypes);
    std::string overloadMismatchMsg(std::string const& name, std::vector<Type*> const& argTypes,
                                    std::string_view context = {},
                                    std::string_view builtinForms = {},
                                    bool suggestDecl = false) const;
    std::string callValueMismatchMsg(Type* calleeType, std::vector<Type*> const& argTypes) const;
    bool isAssignable(Type* from, Type* to) const;

    // Template function support
    bool inferTypeParams(const std::vector<std::string>& typeParams,
                         const std::vector<FnParam>& params,
                         const std::vector<Type*>& argTypes,
                         std::unordered_map<std::string, Type*>& bindings);
    bool unifyTypeExpr(TypeExpr* texpr, Type* concrete,
                       const std::vector<std::string>& typeParams,
                       std::unordered_map<std::string, Type*>& bindings);
    FuncInfo* tryResolveTemplate(const std::string& name,
                                 const std::vector<Type*>& argTypes,
                                 CallExpr_* callExpr);
    FuncInfo* tryResolveModuleTemplate(ModuleInfo* home, const std::string& name,
                                       const std::deque<FuncInfo>& overloads,
                                       const std::vector<Type*>& argTypes,
                                       CallExpr_* callExpr);
    FuncInfo* monomorphize(FuncInfo& templateFI,
                           const std::unordered_map<std::string, Type*>& bindings,
                           const std::vector<Type*>& typeArgs,
                           CallExpr_* callExpr);

    // Template struct/enum monomorphization
    StructType* monomorphizeStruct(const std::string& name, const std::vector<Type*>& typeArgs, SourceRange loc);
    EnumType* monomorphizeEnum(const std::string& name, const std::vector<Type*>& typeArgs, SourceRange loc);

    // Generic type alias resolution
    Type* resolveTypeAlias(const std::string& name, const std::vector<Type*>& typeArgs, SourceRange loc);

    // Type utilities
    bool isNumeric(Type* t) const;
    // A truth value for `&&` / `||` (and `if`): Bool, or Int.
    bool isTruthScalar(Type* t) const {
        return t == compiler_.boolType() || t == compiler_.intType();
    }
    bool isBoolComposite(Type* t) const;
    bool isIntComposite(Type* t) const;
    // Returns true if t is Complex, or recursively an Array/List/Tuple whose
    // element or field type contains Complex. Used to reject ordering
    // operators (<, <=, >, >=) on values that contain a Complex anywhere --
    // complex numbers have no total order.
    bool containsComplex(Type* t) const;
    bool typesEqual(Type* a, Type* b) const;
    // Compare types by structural string representation. Used to recognise that
    // a stale Type* in Compiler::dynamicVars_ refers to the same logical type as
    // a freshly resolved one (e.g. after a module re-compile creates new
    // StructType pointers for the same struct name).
    bool typesNominallyEqual(Type* a, Type* b) const;
    int numericRank(Type* t) const;
    Type* commonNumericType(Type* a, Type* b, bool isDiv = false) const;
    Type* elementwiseArithType(BinaryOpExpr::Op op, Type* left, Type* right) const;
    Type* comparisonResultType(Type* a, Type* b) const;

    // Constraint checking
    void checkConstraintDecl(ConstraintDeclNode* decl);
    ConstraintPattern buildConstraintPattern(TypeExpr* expr);
    bool matchConstraintPattern(Type* concrete, const ConstraintPattern& pattern);
    bool checkConstraint(Type* concreteType, const std::string& constraintName,
                         const std::string& typeParamName, const std::string& contextName,
                         SourceRange loc, bool emitError = true);
    bool checkWhereConstraints(const std::vector<WhereConstraint>& constraints,
                               const std::unordered_map<std::string, Type*>& bindings,
                               const std::string& contextName, bool emitError = true);
    bool hasBuiltinOperator(const std::string& opName, Type* lhs, Type* rhs);

    // Existential ("some C") object-safety analysis (Phase 0).
    //
    // Determines whether a constraint may be used as an existential type. A
    // structural constraint is existential-safe iff every required function has
    // exactly one parameter that is *exactly* the constraint's type variable
    // (the dispatching argument), no other parameter mentions that type
    // variable, and the return type either omits it or is exactly it (re-packed
    // on the way out). A composition is safe iff all of its components are.
    // Type-set/union and empty constraints are not existential-safe.
    //
    // Pure compile-time analysis: it never resolves overloads or touches the VM.
    // The Phase 1 `some C` checker calls this at the use site and emits `reason`
    // as a diagnostic when !ok.
    struct ExistentialSafety {
        bool ok = false;
        std::string reason;   // explanation when !ok (shown at the use site)
    };
    ExistentialSafety isExistentialSafe(const std::string& constraintName);
    // Path-based recursive worker; `visited` is the current composition path
    // (entries erased on the way out) so DAG reuse isn't mistaken for a cycle.
    ExistentialSafety isExistentialSafeRec(const std::string& constraintName,
                                           std::set<std::string>& visited);
    // Intern (and classify, on first use) the `some C` existential type.
    ExistentialType* existentialTypeFor(const std::string& constraintName);
public:
    // Resolve the witness dictionary for packing a `concreteType` value into
    // `some constraintName`: appends, in canonical method order, the global code
    // index of each required function resolved for concreteType. Returns false
    // (with `err`) if a required function is not a user/template function (e.g.
    // satisfied only by a builtin). Callers must have validated satisfaction.
    // Public: invoked by codegen at pack sites.
    bool materializeWitness(Type* concreteType, const std::string& constraintName,
                            std::vector<u32>& outIndices, std::string& err);
private:

    // One entry per witnessable method of a constraint, in canonical order --
    // the SAME order used by materializeWitness (pack) and witness dispatch.
    // reqFn points into the owning ConstraintInfo; typeParam is that
    // constraint's dispatching type variable.
    struct WitnessMethod {
        std::string name;
        const ConstraintInfo::ReqFn* reqFn;
        std::string typeParam;
    };
    bool collectWitnessMethods(const std::string& constraintName,
                               std::vector<WitnessMethod>& out,
                               std::set<std::string>& visited);
    // If `name(argTypes)` is a witness dispatch on an existential receiver
    // (Phase 3: single argument, T-free return), mark the call node with the
    // method slot and return its result type; otherwise return nullptr.
    Type* tryInferWitnessDispatch(CallExpr_* expr, const std::string& name,
                                  const std::vector<Type*>& argTypes);

    // Auto-map helpers (shared between inferCall and inferBinaryOp)
    AutoMapArg extractAutoMapAnnotation(Expr* expr) const;
    Type* unwrapAutoMapLayers(Type* type, int depth, bool& isList, SourceRange loc,
                              bool* isPVec = nullptr);
    Type* wrapAutoMapResult(Type* scalarResult, const AutoMapArg& leftAM,
                            const AutoMapArg& rightAM, bool anyList, bool anyPVec = false);
    // Scalar '$' rules, shared by the plain and the @-auto-mapped paths so both
    // accept the same operand types. Returns nullptr when no rule applies (the
    // caller then falls through to operator-overload lookup).
    Type* concatResultType(Type* leftType, Type* rightType, SourceRange loc);
    // An empty collection literal -- [], #[], [:], #[:], Set(), List(). These
    // carry no element type of their own, so wherever one appears in a position
    // whose type is already known -- a call argument, a struct field, an
    // element of an annotated literal -- that type is handed to it as the
    // expected type instead of letting it fail to infer.
    static bool isEmptyCollectionLiteral(Expr* expr);
    // `inner` if `child` is an empty collection literal, else nullptr -- the
    // expected type to pass down when inferring a nested literal's part.
    static Type* expectedForEmptyLiteral(Expr* child, Type* inner) {
        return (inner && isEmptyCollectionLiteral(child)) ? inner : nullptr;
    }
    // Element type of an expected Array / persistent vector / List / Set type,
    // or nullptr when the expected type is something else (or absent).
    static Type* expectedElemType(Type* expectedType);
    // The type an empty collection literal ([], [:], #[], #[:], Set(), List())
    // must have to be the argument at holeIndex of a call to `name`: the type
    // every overload that fits the other arguments expects there. Returns
    // nullptr when no overload fits or the candidates disagree, leaving the
    // literal to report that its own type cannot be inferred.
    Type* deduceEmptyLiteralParamType(std::string const& name,
                                      std::vector<Type*> const& argTypes,
                                      size_t holeIndex);

    void error(SourceRange loc, const std::string& msg);

    // Pre-scan: recursively find and register all dynamic variable declarations
    void prescanDynVars(ASTNode* node);
};

} // namespace ts

#endif /* type_checker_hpp */

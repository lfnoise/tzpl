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
//  type_checker.cpp
//  lang
//
//  Source-to-sink type checker implementation
//

#include "type_checker.hpp"
#include "module_compiler.hpp"
#include "builtins.hpp"
#include "value.hpp"
#include "diagnostic.hpp"
#include <unordered_set>

namespace ts {



TypeChecker::TypeChecker(Compiler& compiler, ModuleCompiler* mc)
    : compiler_(compiler), moduleCompiler_(mc), rtRestricted_(compiler.isRTRestricted()) {}

namespace {
// The same entry reached both ways (an imported name) needs no replacing.
// Constraints are copied on import, so they are always replaced (harmless).
template <class T> bool sameEntry(T* a, T* b) { return a == b; }
bool sameEntry(TypeChecker::ConstraintInfo const&, TypeChecker::ConstraintInfo const&) { return false; }

// Put the module's entry for each name in place, remembering the caller's.
template <class Map, class Src, class Log>
void replaceNames(Map& dst, Src const& src, Log& log) {
    for (auto const& [name, v] : src) {
        auto it = dst.find(name);
        if (it != dst.end() && sameEntry(it->second, v)) continue;
        std::optional<typename Map::mapped_type> prev;
        if (it != dst.end()) prev = it->second;
        log.push_back({name, std::move(prev)});
        dst[name] = v;
    }
}
template <class Map, class Log>
void restoreNames(Map& dst, Log& log) {
    for (auto it = log.rbegin(); it != log.rend(); ++it) {
        if (it->second) dst[it->first] = *it->second;
        else dst.erase(it->first);
    }
}
}  // namespace

TypeChecker::ImportedModuleScopeGuard::ImportedModuleScopeGuard(TypeChecker& tc, ModuleInfo* mod,
                                                                bool typesOnly)
    : tc(tc) {
    if (!mod) return;
    // Switch source context to module's source for correct error diagnostics
    savedSourceFilePath = tc.sourceFilePath_;
    savedSourceText = tc.sourceText_;
    if (!mod->sourceFilePath.empty()) {
        tc.sourceFilePath_ = mod->sourceFilePath;
        tc.sourceText_ = mod->sourceText;
    }
    // The module's types, aliases and constraints win over any of the
    // caller's of the same name: the declaration is the module's.
    replaceNames(tc.structTypes_, mod->allStructTypes, replacedStructs);
    replaceNames(tc.enumTypes_, mod->allEnumTypes, replacedEnums);
    replaceNames(tc.typeAliases_, mod->allTypeAliases, replacedAliases);
    replaceNames(tc.constraints_, mod->allConstraints, replacedConstraints);
    if (typesOnly) return;
    // Merge module's internal functions into type checker scope
    for (const auto& [name, overloads] : mod->allFunctions) {
        auto& existing = tc.functions_[name];
        addedFunctions.push_back({name, existing.size()});
        for (const auto& fi : overloads) {
            // Avoid duplicates: skip if already present. Templates have no
            // global slot (globalIndex 0 for all of them), so compare their
            // declarations instead, or every template overload after the
            // first would be dropped.
            bool found = false;
            for (const auto& ef : existing) {
                bool same = fi.isTemplate || ef.isTemplate
                    ? ef.isTemplate == fi.isTemplate && ef.declNode == fi.declNode
                    : ef.globalIndex == fi.globalIndex;
                if (same) { found = true; break; }
            }
            if (found) continue;
            existing.push_back(fi);
            // A template local to the module has no sourceModule there. An
            // instance made here (a template the body calls) is the module's
            // too: codegen reads its globals in the module's scope.
            if (fi.isTemplate && !fi.sourceModule) existing.back().sourceModule = mod;
        }
    }
    // Merge global variables. The body is the module's: its own globals,
    // private ones included, win over any of the caller's of the same name.
    for (const auto& [name, vi] : mod->allGlobalVars) {
        auto it = tc.globalVars_.find(name);
        if (it != tc.globalVars_.end() && it->second.globalIndex == vi.globalIndex
            && it->second.type == vi.type) continue;  // already the same global
        std::optional<VarInfo> prev;
        if (it != tc.globalVars_.end()) prev = it->second;
        replacedGlobals.push_back({name, std::move(prev)});
        tc.globalVars_[name] = vi;
    }
}

TypeChecker::ImportedModuleScopeGuard::~ImportedModuleScopeGuard() {
    // Restore source context
    tc.sourceFilePath_ = savedSourceFilePath;
    tc.sourceText_ = savedSourceText;
    // Undo function additions by truncating back to original sizes
    for (auto& [name, origSize] : addedFunctions) {
        auto it = tc.functions_.find(name);
        if (it != tc.functions_.end()) {
            it->second.resize(origSize);
            if (it->second.empty()) tc.functions_.erase(it);
        }
    }
    // Restore the caller's globals, types, aliases and constraints
    restoreNames(tc.globalVars_, replacedGlobals);
    restoreNames(tc.constraints_, replacedConstraints);
    restoreNames(tc.typeAliases_, replacedAliases);
    restoreNames(tc.enumTypes_, replacedEnums);
    restoreNames(tc.structTypes_, replacedStructs);
}

bool TypeChecker::checkRTSafety(const FuncInfo* func, const std::string& name, SourceRange loc) {
    if (rtRestricted_ && func && !func->rtSafe) {
        if (fnBodyDepth_ > 0 && isDependencyModule_) {
            // Inside a function body: defining a wrapper around a non-RT-safe
            // function is legal in any module -- taint the enclosing function
            // (it becomes non-RT-safe too); the error fires at its own
            // RT-reachable call sites instead. Mirrors the rtOnly branch below,
            // and lets a silo module `import audio_engine.*` (which defines
            // loadSampleBank and other NRT wrappers) without a spurious error.
            bodySawUnsafe_ = true;
            return true;
        }
        error(loc, "Function '" + name + "' is not real-time safe and cannot be "
                   "called when compiling for a real-time VM");
        return false;
    }
    if (!rtRestricted_ && func && func->rtOnly) {
        if (fnBodyDepth_ > 0) {
            // Inside a function body: defining a silo-only wrapper is legal in
            // any module -- taint the enclosing function; the error fires at
            // its own call sites instead.
            bodySawRTOnly_ = true;
            return true;
        }
        error(loc, "Function '" + name + "' is silo-only: it needs the real-time "
                   "silo context and can only be called from code compiled for a "
                   "silo VM (siloLoad/siloEval)");
        return false;
    }
    return true;
}

void TypeChecker::pushScope() {
    scopes_.emplace_back();
}

void TypeChecker::popScope() {
    scopes_.pop_back();
}

void TypeChecker::declareVar(const std::string& name, Type* type, bool isMutable) {
    if (scopes_.empty()) {
        // Global scope — reuse existing slot when shadowing (REPL re-declaration)
        auto it = globalVars_.find(name);
        u32 globalIdx;
        // Phase 4g.5: inline-composite globals occupy sizeWords_ consecutive
        // slots so their payload is stored inline; everything else is one slot.
        // Complex and Fraction are the exception: a global holds them BOXED
        // (one word, an Obj*; codegen's emitGlobalStore / emitGlobalLoad box
        // and unbox), so the slot is a GC root like any pointer's.
        bool boxed = type && (type == compiler_.complexType() || type == compiler_.fractionType());
        bool inlineMulti = type && !boxed
            && type->repr_ == Type::Repr::Inline
            && type->sizeWords_ > 1;
        // GC roots must use storesObjPtr(), the runtime question "does a Word
        // holding this type contain an Obj*", NOT isObjType() (the type-system
        // taxonomy, which is true for ALL enums). A DiscriminantEnum (all-void
        // enum like Rate) is stored as an i64 tag and storesObjPtr() is false;
        // flagging such a global as an Obj root makes the GC dereference the
        // tag as a pointer and crash.
        //
        // Reuse the slot ONLY when the re-declared type is the same type
        // (interned, so pointer equality). A type-CHANGING rebind must get a
        // fresh slot: the VM's per-slot GC root flags are installed once and
        // never re-synced for pre-existing slots, so flipping obj-ness in the
        // compiler alone leaves the VM marking a scalar word as a root (or
        // vice versa); and a rebind to a multi-word inline composite would
        // write sizeWords words over a one-slot global, clobbering whichever
        // globals happen to live in the neighboring slots. The old slot keeps
        // its old flag and value (compiled code that captured the old binding
        // still reads a type-consistent slot).
        if (it != globalVars_.end() && it->second.type == type) {
            globalIdx = it->second.globalIndex;
        } else if (inlineMulti) {
            globalIdx = compiler_.addInlineDataGlobal((u32)type->sizeWords_, type);
        } else {
            globalIdx = compiler_.addDataGlobal(boxed || (type ? storesObjPtrUnboxed(type) : true));
        }
        VarInfo info{};
        info.type = type;
        info.isMutable = isMutable;
        info.isGlobal = true;
        info.globalIndex = globalIdx;
        globalVars_[name] = info;
    } else {
        VarInfo info{};
        info.type = type;
        info.isMutable = isMutable;
        scopes_.back()[name] = info;
    }
}

VarInfo* TypeChecker::lookupVar(const std::string& name) {
    // Search scopes from innermost to outermost
    for (int i = (int)scopes_.size() - 1; i >= 0; --i) {
        auto it = scopes_[i].find(name);
        if (it != scopes_[i].end()) {
            // Detect cross-lambda-boundary capture
            if (lambdaBoundary_ >= 0 && i < lambdaBoundary_ && currentCaptures_) {
                // Deduplicate by name
                LambdaExprNode::CapturedVar* existing = nullptr;
                for (auto& cap : *currentCaptures_) {
                    if (cap.name == name) { existing = &cap; break; }
                }
                bool byRef = it->second.isMutable;
                if (!existing) {
                    LambdaExprNode::CapturedVar cv;
                    cv.name = name;
                    cv.type = it->second.type;
                    cv.byReference = byRef;
                    currentCaptures_->push_back(cv);
                } else if (byRef && !existing->byReference) {
                    // First reference was a propagated one that didn't know
                    // the var is mutable; promote it. (Shouldn't happen given
                    // the propagation path also reads isMutable, but harmless.)
                    existing->byReference = true;
                }
                // Mark the declaring var as captured-by-closure so codegen
                // can allocate its slot as an open-upvalue location. Only
                // mutable captures need this; immutable captures stay
                // value-snapshot.
                if (byRef) {
                    it->second.isCapturedMutably = true;
                    if (it->second.varDeclNode) {
                        it->second.varDeclNode->capturedByClosure = true;
                    }
                }
            }
            return &it->second;
        }
    }
    // Check globals (NOT captured - accessed via op_load_global directly)
    auto it = globalVars_.find(name);
    if (it != globalVars_.end()) {
        return &it->second;
    }
    return nullptr;
}

void TypeChecker::noteWildcardImportedType(std::string const& name, Type* type,
                                           std::string const& module) {
    Type* prev = nullptr;
    if (auto it = structTypes_.find(name); it != structTypes_.end()) prev = it->second;
    else if (auto eit = enumTypes_.find(name); eit != enumTypes_.end()) prev = eit->second;
    auto origin = importedTypeModule_.find(name);
    // The same type reached by two import paths (a re-export) is fine; a
    // different one from another module is ambiguous.
    if (prev && prev != type && origin != importedTypeModule_.end() && origin->second != module) {
        ambiguousImportedTypes_[name] = origin->second + "' and '" + module;
    }
    importedTypeModule_[name] = module;
}

bool TypeChecker::reportAmbiguousType(std::string const& name, SourceRange loc) {
    auto it = ambiguousImportedTypes_.find(name);
    if (it == ambiguousImportedTypes_.end()) return false;
    error(loc, "Type '" + name + "' is defined by both '" + it->second +
          "', imported with .*; import the one you mean by name (import <module>.{" + name +
          "}) or import a module under an alias");
    return true;
}

void TypeChecker::error(SourceRange loc, const std::string& msg) {
    errors_.push_back(CompileError(CompileError::TypeError, loc, msg,
                                   sourceFilePath_, sourceText_));
}

// --- Check program ---

void TypeChecker::registerBuiltins() {
    registerBuiltinFunctions(compiler_, functions_);

    // Register host-provided global foreign functions
    for (auto& entry : compiler_.foreignFunctions()) {
        u32 idx = compiler_.addCodeGlobal();
        auto* prim = new Primitive(compiler_.voidType());
        prim->cfun_ = entry.cfun;
        prim->pure_ = entry.pure;
        prim->rtSafe_ = entry.rtSafe;
        prim->rtOnly_ = entry.rtOnly;
        prim->ffiData_ = entry.ffiData;
        compiler_.global(idx).o = prim;

        FuncInfo info;
        info.returnType = entry.returnType;
        info.paramTypes = entry.paramTypes;
        info.globalIndex = idx;
        info.bodyChecked = true;
        info.isBuiltin = true;
        info.rtSafe = entry.rtSafe;
        info.rtOnly = entry.rtOnly;
        functions_[entry.name].push_back(info);
    }

    // Register built-in Option<T> template enum: enum Option<T> { some T, none }
    if (!syntheticOptionDecl_) {
        SourceRange noLoc{};
        std::vector<UnionCase> cases;
        cases.push_back(UnionCase{"some", std::make_unique<NamedTypeNode>(noLoc, "T"), noLoc});
        cases.push_back(UnionCase{"none", nullptr, noLoc});
        syntheticOptionDecl_ = std::make_unique<UnionDeclNode>(
            noLoc, "Option", std::vector<std::string>{"T"}, std::move(cases));
        syntheticOptionDecl_->isPrivate = true;  // prevent export -- owned by TypeChecker, not module AST
        templateEnums_["Option"] = syntheticOptionDecl_.get();
    }

    // Build synthetic std ModuleInfo from all builtins
    if (!stdModuleInfo_) {
        stdModuleInfo_ = std::make_unique<ModuleInfo>();
        stdModuleInfo_->canonicalPath = "<builtin:std>";
        stdModuleInfo_->moduleName = "std";
        for (auto& [name, overloads] : functions_) {
            ExportEntry entry;
            entry.kind = ExportEntry::Func;
            entry.name = name;
            entry.funcOverloads = overloads;
            if (!overloads.empty()) {
                entry.globalIndex = overloads[0].globalIndex;
            }
            stdModuleInfo_->exports[name] = std::move(entry);
        }
        // Also export Option template enum
        {
            ExportEntry entry;
            entry.kind = ExportEntry::TemplateEnumT;
            entry.name = "Option";
            entry.templateEnumDecl = syntheticOptionDecl_.get();
            stdModuleInfo_->exports["Option"] = std::move(entry);
        }
        importedModules_["std"] = stdModuleInfo_.get();
    }
}

void TypeChecker::check(Program& program) {
    // Register built-in math functions before user declarations
    registerBuiltins();

    // Phase 0: Process import declarations (before any other registration)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::ImportDecl) {
            checkImportDecl(static_cast<ImportDeclNode*>(item.get()));
        }
    }

    // If any import failed, stop here to avoid cascading errors
    if (hasErrors()) return;

    // First pass: register all struct and enum type names (empty shells)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::StructDecl) {
            auto* sd = static_cast<StructDeclNode*>(item.get());
            importedTypeReExport_.erase(sd->name);
            if (!sd->typeParams.empty()) {
                templateStructs_[sd->name] = sd;
                sd->resolvedType = nullptr;
                continue;
            }
            NameTypePairVec empty(rt::STLAllocator<NameTypePair>(nullptr));
            auto* structType = new StructType(compiler_.intern(sd->name), std::move(empty), sd->isTupleStruct);
            structTypes_[sd->name] = structType;
            ambiguousImportedTypes_.erase(sd->name);   // a local declaration wins
            sd->resolvedType = structType;
        }
    }
    for (auto& item : program.items) {
        if (item->kind == ASTNode::UnionDecl) {
            auto* ud = static_cast<UnionDeclNode*>(item.get());
            importedTypeReExport_.erase(ud->name);
            if (!ud->typeParams.empty()) {
                templateEnums_[ud->name] = ud;
                ud->resolvedType = nullptr;
                continue;
            }
            NameTypePairVec empty(rt::STLAllocator<NameTypePair>(nullptr));
            auto* enumType = new EnumType(compiler_.intern(ud->name), std::move(empty));
            enumTypes_[ud->name] = enumType;
            ud->resolvedType = enumType;
        }
    }

    // Register type aliases (after struct/enum names, before resolving fields/cases)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::TypeAliasDecl) {
            auto* ta = static_cast<TypeAliasDeclNode*>(item.get());
            importedTypeReExport_.erase(ta->name);
            if (!ta->typeParams.empty()) {
                // Generic alias: store unresolved (like template structs)
                templateTypeAliases_[ta->name] = ta;
            } else {
                // Concrete alias: resolve immediately
                Type* resolved = resolveTypeExpr(ta->typeExpr.get());
                typeAliases_[ta->name] = resolved;
                ta->resolvedType = resolved;
            }
        }
    }

    // Second pass: resolve field/case types (all type names and aliases now registered)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::StructDecl) {
            auto* sd = static_cast<StructDeclNode*>(item.get());
            if (!sd->typeParams.empty()) continue;
            NameTypePairVec fields(rt::STLAllocator<NameTypePair>(nullptr));
            for (auto& field : sd->fields) {
                Type* t = resolveTypeExpr(field.typeExpr.get());
                fields.push_back(NameTypePair{compiler_.intern(field.name), t});
            }
            static_cast<StructType*>(sd->resolvedType)->setFields(std::move(fields));
        }
    }
    for (auto& item : program.items) {
        if (item->kind == ASTNode::UnionDecl) {
            auto* ud = static_cast<UnionDeclNode*>(item.get());
            if (!ud->typeParams.empty()) continue;
            NameTypePairVec cases(rt::STLAllocator<NameTypePair>(nullptr));
            for (auto& ucase : ud->cases) {
                Type* t = ucase.typeExpr ? resolveTypeExpr(ucase.typeExpr.get()) : compiler_.voidType();
                cases.push_back(NameTypePair{compiler_.intern(ucase.name), t});
            }
            static_cast<EnumType*>(ud->resolvedType)->setCases(std::move(cases));
        }
    }

    // Phase 0+: re-classify all named types now that all field/case types
    // are known. The first setFields/setCases call on a type may have happened
    // before its dependencies were classified (e.g. struct P { tag Color }
    // where Color is an enum processed in a later loop). The layout_ vector
    // is derived from storesObjPtr() which depends on the dependency's
    // classification, so we recompute it here.
    //
    // Iterate to a fixpoint. A single struct-then-enum pass is not enough for
    // mutually-recursive types: re-classifying one type can newly mark a
    // dependency recursive (isRecursive_ is sticky), which flips that
    // dependency from a multi-word inline layout to a 1-word Heap layout, which
    // in turn changes the layout of everything that embeds it. We repeat until
    // the set of recursive types stops growing -- the pass that discovers no
    // new recursion has re-derived every layout against the final, complete
    // recursion set, so all inline-payload offsets agree. Recursion only ever
    // grows (monotone) and the type set is finite, so this converges; the
    // iteration cap is a safety backstop.
    auto countRecursiveTypes = [&]() {
        size_t n = 0;
        for (auto& kv : structTypes_) if (kv.second->isRecursive_) ++n;
        for (auto& kv : enumTypes_)   if (kv.second->isRecursive_) ++n;
        return n;
    };
    size_t prevRecursive = SIZE_MAX;
    for (int pass = 0; pass < 64; ++pass) {
        for (auto& kv : structTypes_) {
            StructType* st = kv.second;
            st->setFields(NameTypePairVec(st->fields_));
        }
        for (auto& kv : enumTypes_) {
            EnumType* et = kv.second;
            et->setCases(NameTypePairVec(et->cases_));
        }
        size_t now = countRecursiveTypes();
        if (now == prevRecursive) break;
        prevRecursive = now;
    }

    // Register constraints (after types/aliases, before functions)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::ConstraintDecl) {
            checkConstraintDecl(static_cast<ConstraintDeclNode*>(item.get()));
        }
    }

    // Desugar constraint-as-param-type sugar before function registration
    for (auto& item : program.items) {
        if (item->kind == ASTNode::FnDecl) {
            desugarConstraintParams(static_cast<FnDeclNode*>(item.get()));
        }
    }

    // Register all function declarations at global scope
    for (auto& item : program.items) {
        if (item->kind == ASTNode::FnDecl) {
            auto* fn = static_cast<FnDeclNode*>(item.get());

            // Check if the last param is variadic
            bool hasVariadic = !fn->params.empty() && fn->params.back().isVariadic;

            // Template functions: register without resolving param types
            // Untyped variadic functions are always templates (type depends on call site)
            if (!fn->typeParams.empty() || (hasVariadic && !fn->params.back().typeExpr)) {
                FuncInfo info{};
                info.isTemplate = true;
                info.typeParams = fn->typeParams;
                info.declNode = fn;
                info.isAsync = fn->isAsync;
                info.returnType = nullptr;
                info.globalIndex = 0;  // no global slot for templates
                if (hasVariadic) {
                    info.isVariadic = true;
                    info.fixedParamCount = (int)fn->params.size() - 1;
                }
                // Count default arguments for templates too
                int numDefaults = 0;
                for (auto& param : fn->params) {
                    if (param.defaultExpr) numDefaults++;
                }
                if (numDefaults > 0) {
                    info.numDefaults = numDefaults;
                    info.minArity = (int)fn->params.size() - numDefaults;
                }
                functions_[fn->name].push_back(info);
                fn->resolvedFuncGlobalIndex = -2;  // sentinel: template
                continue;
            }

            // Resolve parameter types (with preceding params in scope for default inference)
            std::vector<Type*> paramTypes = resolveAllParamTypes(fn->params);

            // Resolve return type (omitted = infer from body)
            Type* retType;
            if (!fn->returnType) {
                retType = nullptr;  // needs inference from body
            } else {
                retType = resolveTypeExpr(fn->returnType.get());
            }

            // If this is a coroutine, the declared return type is the yield type
            // and the function's external type is Coroutine<T>
            if (fn->isCoroutine && retType) {
                retType = compiler_.coroutineType(retType);
            }
            // An async fn's declared return type T becomes the external Future<T>.
            if (fn->isAsync && retType) {
                retType = compiler_.futureType(retType);
            }

            // Count default arguments
            int numDefaults = 0;
            for (auto& param : fn->params) {
                if (param.defaultExpr) numDefaults++;
            }

            // Allocate a global slot for the function's CodeBlock
            u32 globalIdx = compiler_.addCodeGlobal();  // CodeBlock is not a GCObj

            FuncInfo info{};
            info.returnType = retType;
            info.paramTypes = paramTypes;
            info.globalIndex = globalIdx;
            info.isAsync = fn->isAsync;
            if (hasVariadic) {
                info.isVariadic = true;
                info.fixedParamCount = (int)fn->params.size() - 1;
            }
            if (numDefaults > 0) {
                info.numDefaults = numDefaults;
                info.minArity = (int)fn->params.size() - numDefaults;
            }
            // Store AST node for demand-driven inference of omitted return types
            if (retType == nullptr) {
                info.declNode = fn;
            }
            functions_[fn->name].push_back(info);
            fn->resolvedFuncGlobalIndex = (i32)globalIdx;

            // Register partial-arity entries for default arguments
            if (numDefaults > 0) {
                int totalParams = (int)fn->params.size();
                int minArity = totalParams - numDefaults;
                FuncInfo* canonical = &functions_[fn->name].back();
                for (int arity = minArity; arity < totalParams; ++arity) {
                    FuncInfo partialInfo{};
                    partialInfo.returnType = retType;
                    partialInfo.paramTypes = std::vector<Type*>(paramTypes.begin(), paramTypes.begin() + arity);
                    partialInfo.globalIndex = globalIdx;
                    partialInfo.isAsync = fn->isAsync;
                    partialInfo.canonicalFunc = canonical;
                    partialInfo.numDefaults = numDefaults;
                    partialInfo.minArity = minArity;
                    if (retType == nullptr) {
                        partialInfo.declNode = fn;
                    }
                    functions_[fn->name].push_back(partialInfo);
                }
            }
        }
    }

    // Pre-scan: register all dynamic variable declarations (enables forward references)
    for (auto& item : program.items) {
        prescanDynVars(item.get());
    }

    // Second pass: type-check everything (omitted return types inferred on demand)
    for (auto& item : program.items) {
        checkNode(item.get());
    }
}

void TypeChecker::rollbackREPLGlobals() {
    for (auto it = globalVars_.begin(); it != globalVars_.end();) {
        if (!it->second.sourceModulePath.empty()) { ++it; continue; }  // imported
        auto prev = replGlobalsSnapshot_.find(it->first);
        if (prev == replGlobalsSnapshot_.end()) {
            it = globalVars_.erase(it);
        } else {
            it->second = prev->second;
            ++it;
        }
    }
}

void TypeChecker::checkREPLInput(Program& program) {
    clearErrors();
    replGlobalsSnapshot_ = globalVars_;

    // Register builtins only on first call
    if (!builtinsRegistered_) {
        registerBuiltins();
        builtinsRegistered_ = true;
    }

    // Per-eval working state. allImportedModules_ is consumed by codegen
    // (genImportDecl) for the current input only — clearing it prevents the
    // codegen pass from following stale ModuleInfo* pointers from previous
    // evaluations whose modules may have since been re-compiled.
    allImportedModules_.clear();

    // Snapshot mono instance count so codegen only processes instances created
    // during this eval, avoiding dangling sourceModule pointers from previous
    // evals whose modules may have been invalidated and freed.
    snapshotMonoInstances();

    // monoCache_ holds template monomorphizations whose declNode pointers may
    // reference a now-destroyed AST after a dependent module re-compile.
    // REPL programs stay alive (programs vector), but MODULE ASTs are destroyed
    // when the module is invalidated. checkImportDecl handles this by purging
    // monoCache_ entries whose templateDecl matches stale module declNodes.
    // Clearing the cache unconditionally causes 100+ addGlobal calls per eval
    // (one per re-monomorphization), exhausting the rt pool within ~5 evals.
    //
    // TODO: if a user redefines a template function body in the REPL, old
    // monomorphizations may still reference the previous body until the cache
    // is manually invalidated.

    // Phase 0: Process import declarations (before any other registration)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::ImportDecl) {
            checkImportDecl(static_cast<ImportDeclNode*>(item.get()));
        }
    }

    // If any import failed, stop here to avoid cascading errors
    if (hasErrors()) return;

    // Purge stale function entries from modules that were invalidated during
    // sweepStaleModules but not reimported in this eval. Their declNode and
    // sourceModule pointers reference destroyed ASTs/ModuleInfos.
    if (moduleCompiler_) {
        // Collect stale template declNodes for mono cache cleanup
        std::unordered_set<void*> staleDeclNodes;
        for (auto& [name, overloads] : functions_) {
            for (auto& fi : overloads) {
                if (fi.sourceModulePath.empty() || fi.isBuiltin) continue;
                if (!moduleCompiler_->getModule(fi.sourceModulePath)) {
                    if (fi.isTemplate && fi.declNode) {
                        staleDeclNodes.insert((void*)fi.declNode);
                    }
                }
            }
        }
        // Remove all entries from invalidated modules
        for (auto& [name, overloads] : functions_) {
            overloads.erase(
                std::remove_if(overloads.begin(), overloads.end(),
                    [&](const FuncInfo& fi) {
                        if (fi.sourceModulePath.empty() || fi.isBuiltin) return false;
                        return !moduleCompiler_->getModule(fi.sourceModulePath);
                    }),
                overloads.end());
        }
        // Purge mono cache entries referencing stale templates
        if (!staleDeclNodes.empty()) {
            for (auto it = monoCache_.begin(); it != monoCache_.end(); ) {
                if (staleDeclNodes.count(it->first.templateDecl)) {
                    it = monoCache_.erase(it);
                } else {
                    ++it;
                }
            }
        }
    }

    // First pass: register all struct and enum type names (empty shells)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::StructDecl) {
            auto* sd = static_cast<StructDeclNode*>(item.get());
            importedTypeReExport_.erase(sd->name);
            if (!sd->typeParams.empty()) {
                templateStructs_[sd->name] = sd;
                sd->resolvedType = nullptr;
                continue;
            }
            NameTypePairVec empty(rt::STLAllocator<NameTypePair>(nullptr));
            auto* structType = new StructType(compiler_.intern(sd->name), std::move(empty), sd->isTupleStruct);
            structTypes_[sd->name] = structType;
            ambiguousImportedTypes_.erase(sd->name);   // a local declaration wins
            sd->resolvedType = structType;
        }
    }
    for (auto& item : program.items) {
        if (item->kind == ASTNode::UnionDecl) {
            auto* ud = static_cast<UnionDeclNode*>(item.get());
            importedTypeReExport_.erase(ud->name);
            if (!ud->typeParams.empty()) {
                templateEnums_[ud->name] = ud;
                ud->resolvedType = nullptr;
                continue;
            }
            NameTypePairVec empty(rt::STLAllocator<NameTypePair>(nullptr));
            auto* enumType = new EnumType(compiler_.intern(ud->name), std::move(empty));
            enumTypes_[ud->name] = enumType;
            ud->resolvedType = enumType;
        }
    }

    // Register type aliases (after struct/enum names, before resolving fields/cases)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::TypeAliasDecl) {
            auto* ta = static_cast<TypeAliasDeclNode*>(item.get());
            importedTypeReExport_.erase(ta->name);
            if (!ta->typeParams.empty()) {
                templateTypeAliases_[ta->name] = ta;
            } else {
                Type* resolved = resolveTypeExpr(ta->typeExpr.get());
                typeAliases_[ta->name] = resolved;
                ta->resolvedType = resolved;
            }
        }
    }

    // Second pass: resolve field/case types (all type names and aliases now registered)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::StructDecl) {
            auto* sd = static_cast<StructDeclNode*>(item.get());
            if (!sd->typeParams.empty()) continue;
            NameTypePairVec fields(rt::STLAllocator<NameTypePair>(nullptr));
            for (auto& field : sd->fields) {
                Type* t = resolveTypeExpr(field.typeExpr.get());
                fields.push_back(NameTypePair{compiler_.intern(field.name), t});
            }
            static_cast<StructType*>(sd->resolvedType)->setFields(std::move(fields));
        }
    }
    for (auto& item : program.items) {
        if (item->kind == ASTNode::UnionDecl) {
            auto* ud = static_cast<UnionDeclNode*>(item.get());
            if (!ud->typeParams.empty()) continue;
            NameTypePairVec cases(rt::STLAllocator<NameTypePair>(nullptr));
            for (auto& ucase : ud->cases) {
                Type* t = ucase.typeExpr ? resolveTypeExpr(ucase.typeExpr.get()) : compiler_.voidType();
                cases.push_back(NameTypePair{compiler_.intern(ucase.name), t});
            }
            static_cast<EnumType*>(ud->resolvedType)->setCases(std::move(cases));
        }
    }

    // Phase 0+: re-classify all named types now that all field/case types
    // are known. The first setFields/setCases call on a type may have happened
    // before its dependencies were classified (e.g. struct P { tag Color }
    // where Color is an enum processed in a later loop). The layout_ vector
    // is derived from storesObjPtr() which depends on the dependency's
    // classification, so we recompute it here.
    //
    // Iterate to a fixpoint. A single struct-then-enum pass is not enough for
    // mutually-recursive types: re-classifying one type can newly mark a
    // dependency recursive (isRecursive_ is sticky), which flips that
    // dependency from a multi-word inline layout to a 1-word Heap layout, which
    // in turn changes the layout of everything that embeds it. We repeat until
    // the set of recursive types stops growing -- the pass that discovers no
    // new recursion has re-derived every layout against the final, complete
    // recursion set, so all inline-payload offsets agree. Recursion only ever
    // grows (monotone) and the type set is finite, so this converges; the
    // iteration cap is a safety backstop.
    auto countRecursiveTypes = [&]() {
        size_t n = 0;
        for (auto& kv : structTypes_) if (kv.second->isRecursive_) ++n;
        for (auto& kv : enumTypes_)   if (kv.second->isRecursive_) ++n;
        return n;
    };
    size_t prevRecursive = SIZE_MAX;
    for (int pass = 0; pass < 64; ++pass) {
        for (auto& kv : structTypes_) {
            StructType* st = kv.second;
            st->setFields(NameTypePairVec(st->fields_));
        }
        for (auto& kv : enumTypes_) {
            EnumType* et = kv.second;
            et->setCases(NameTypePairVec(et->cases_));
        }
        size_t now = countRecursiveTypes();
        if (now == prevRecursive) break;
        prevRecursive = now;
    }

    // Register constraints (after types/aliases, before functions)
    for (auto& item : program.items) {
        if (item->kind == ASTNode::ConstraintDecl) {
            checkConstraintDecl(static_cast<ConstraintDeclNode*>(item.get()));
        }
    }

    // Desugar constraint-as-param-type sugar before function registration
    for (auto& item : program.items) {
        if (item->kind == ASTNode::FnDecl) {
            desugarConstraintParams(static_cast<FnDeclNode*>(item.get()));
        }
    }

    // Register all function declarations at global scope
    for (auto& item : program.items) {
        if (item->kind == ASTNode::FnDecl) {
            auto* fn = static_cast<FnDeclNode*>(item.get());
            bool hasVariadic = !fn->params.empty() && fn->params.back().isVariadic;

            if (!fn->typeParams.empty() || (hasVariadic && !fn->params.back().typeExpr)) {
                FuncInfo info{};
                info.isTemplate = true;
                info.typeParams = fn->typeParams;
                info.declNode = fn;
                info.isAsync = fn->isAsync;
                info.returnType = nullptr;
                info.globalIndex = 0;
                if (hasVariadic) {
                    info.isVariadic = true;
                    info.fixedParamCount = (int)fn->params.size() - 1;
                }
                // Count default arguments for templates too
                int numDefaults = 0;
                for (auto& param : fn->params) {
                    if (param.defaultExpr) numDefaults++;
                }
                if (numDefaults > 0) {
                    info.numDefaults = numDefaults;
                    info.minArity = (int)fn->params.size() - numDefaults;
                }
                functions_[fn->name].push_back(info);
                fn->resolvedFuncGlobalIndex = -2;
                continue;
            }

            std::vector<Type*> paramTypes = resolveAllParamTypes(fn->params);

            Type* retType;
            if (!fn->returnType) {
                retType = nullptr;
            } else {
                retType = resolveTypeExpr(fn->returnType.get());
            }

            // If this is a coroutine, the declared return type is the yield type
            // and the function's external type is Coroutine<T>
            if (fn->isCoroutine && retType) {
                retType = compiler_.coroutineType(retType);
            }
            if (fn->isAsync && retType) {
                retType = compiler_.futureType(retType);
            }

            // In REPL mode, check if there's an existing overload with matching
            // param types so we can replace it instead of appending a duplicate.
            auto& overloads = functions_[fn->name];
            FuncInfo* existing = nullptr;
            for (auto& fi : overloads) {
                if (fi.isTemplate) continue;
                if (fi.paramTypes.size() == paramTypes.size()) {
                    bool match = true;
                    for (size_t i = 0; i < paramTypes.size(); ++i) {
                        if (fi.paramTypes[i] != paramTypes[i]) { match = false; break; }
                    }
                    if (match) { existing = &fi; break; }
                }
            }

            // Count default arguments
            int numDefaults = 0;
            for (auto& param : fn->params) {
                if (param.defaultExpr) numDefaults++;
            }

            if (existing) {
                // Reuse the existing global slot so the new body overwrites the old one
                existing->returnType = retType;
                existing->bodyChecked = false;
                existing->declNode = (retType == nullptr) ? fn : nullptr;
                if (numDefaults > 0) {
                    existing->numDefaults = numDefaults;
                    existing->minArity = (int)fn->params.size() - numDefaults;
                }
                fn->resolvedFuncGlobalIndex = (i32)existing->globalIndex;
            } else {
                u32 globalIdx = compiler_.addCodeGlobal();

                FuncInfo info{};
                info.returnType = retType;
                info.paramTypes = paramTypes;
                info.globalIndex = globalIdx;
                info.isAsync = fn->isAsync;
                if (hasVariadic) {
                    info.isVariadic = true;
                    info.fixedParamCount = (int)fn->params.size() - 1;
                }
                if (numDefaults > 0) {
                    info.numDefaults = numDefaults;
                    info.minArity = (int)fn->params.size() - numDefaults;
                }
                if (retType == nullptr) {
                    info.declNode = fn;
                }
                overloads.push_back(info);
                fn->resolvedFuncGlobalIndex = (i32)globalIdx;

                // Register partial-arity entries for default arguments
                if (numDefaults > 0) {
                    int totalParams = (int)fn->params.size();
                    int minArity = totalParams - numDefaults;
                    FuncInfo* canonical = &overloads.back();
                    for (int arity = minArity; arity < totalParams; ++arity) {
                        FuncInfo partialInfo{};
                        partialInfo.returnType = retType;
                        partialInfo.paramTypes = std::vector<Type*>(paramTypes.begin(), paramTypes.begin() + arity);
                        partialInfo.globalIndex = globalIdx;
                        partialInfo.canonicalFunc = canonical;
                        partialInfo.numDefaults = numDefaults;
                        partialInfo.minArity = minArity;
                        if (retType == nullptr) {
                            partialInfo.declNode = fn;
                        }
                        overloads.push_back(partialInfo);
                    }
                }
            }
        }
    }

    // Pre-scan: register all dynamic variable declarations (enables forward references)
    for (auto& item : program.items) {
        prescanDynVars(item.get());
    }

    // Second pass: type-check everything
    for (auto& item : program.items) {
        checkNode(item.get());
    }
}

// --- Pre-scan for dynamic variable declarations ---

void TypeChecker::prescanDynVars(ASTNode* node) {
    if (!node) return;
    switch (node->kind) {
        case ASTNode::VarDecl: {
            auto* decl = static_cast<VarDeclNode*>(node);
            if (decl->isDynamic) {
                Type* varType = nullptr;
                if (decl->typeExpr) {
                    varType = resolveTypeExpr(decl->typeExpr.get());
                } else if (decl->init) {
                    // Extract type from simple literals only — avoid inferExpr
                    // which could reference not-yet-registered dynamic vars
                    switch (decl->init->kind) {
                        case ASTNode::IntLiteral:     varType = compiler_.intType(); break;
                        case ASTNode::FloatLiteral:   varType = compiler_.floatType(); break;
                        case ASTNode::BoolLiteral:    varType = compiler_.boolType(); break;
                        case ASTNode::StringLiteral:  varType = compiler_.stringType(); break;
                        case ASTNode::SymbolLiteral:  varType = compiler_.symbolType(); break;
                        case ASTNode::ImaginaryLiteral: varType = compiler_.complexType(); break;
                        default: break;  // complex init — will be registered by another decl
                    }
                }
                if (varType) {
                    auto* existing = compiler_.lookupDynVar(decl->name);
                    if (!existing) {
                        u32 idx;
                        compiler_.registerDynVar(decl->name, varType, idx);
                    } else if (typesNominallyEqual(existing->type, varType)) {
                        // Refresh the stored Type*. The existing entry may hold a
                        // pointer from a previous TypeChecker whose user-defined
                        // StructType pointers have been replaced. Without this,
                        // builtin overload resolvers (which compare element types
                        // by pointer) and checkVarDecl produce a cascade of false
                        // type errors when a module is re-compiled.
                        compiler_.refreshDynVarType(decl->name, varType);
                    }
                    // Else: leave the existing type alone — checkVarDecl will detect
                    // the genuine type mismatch and report it at the offending decl.
                }
            }
            break;
        }
        case ASTNode::Block: {
            auto* block = static_cast<BlockStmt*>(node);
            for (auto& stmt : block->stmts) prescanDynVars(stmt.get());
            break;
        }
        case ASTNode::FnDecl: {
            auto* fn = static_cast<FnDeclNode*>(node);
            // Skip functions whose bodies failed to parse — their AST is unreliable.
            if (fn->hasParseError) break;
            if (fn->body) prescanDynVars(fn->body.get());
            break;
        }
        case ASTNode::IfStmt: {
            auto* ifStmt = static_cast<IfStmtNode*>(node);
            prescanDynVars(ifStmt->thenBranch.get());
            if (ifStmt->elseBranch) prescanDynVars(ifStmt->elseBranch.get());
            break;
        }
        case ASTNode::WhileStmt: {
            auto* ws = static_cast<WhileStmtNode*>(node);
            prescanDynVars(ws->body.get());
            break;
        }
        case ASTNode::ForStmt: {
            auto* fs = static_cast<ForStmtNode*>(node);
            prescanDynVars(fs->body.get());
            break;
        }
        case ASTNode::SwitchStmt: {
            auto* ss = static_cast<SwitchStmtNode*>(node);
            for (auto& c : ss->cases) prescanDynVars(c.body.get());
            break;
        }
        default:
            break;
    }
}

// --- Check nodes ---

void TypeChecker::checkNode(ASTNode* node) {
    switch (node->kind) {
        case ASTNode::Block:
            checkBlock(static_cast<BlockStmt*>(node));
            break;
        case ASTNode::ImportDecl:
            // Already processed in Phase 0
            break;
        case ASTNode::LetDecl:
            checkLetDecl(static_cast<LetDeclNode*>(node));
            break;
        case ASTNode::VarDecl:
            checkVarDecl(static_cast<VarDeclNode*>(node));
            break;
        case ASTNode::ConstDecl:
            checkConstDecl(static_cast<ConstDeclNode*>(node));
            break;
        case ASTNode::FnDecl:
            checkFnDecl(static_cast<FnDeclNode*>(node));
            break;
        case ASTNode::StructDecl:
            checkStructDecl(static_cast<StructDeclNode*>(node));
            break;
        case ASTNode::UnionDecl:
            checkUnionDecl(static_cast<UnionDeclNode*>(node));
            break;
        case ASTNode::IfStmt:
            checkIfStmt(static_cast<IfStmtNode*>(node));
            break;
        case ASTNode::WhileStmt:
            checkWhileStmt(static_cast<WhileStmtNode*>(node));
            break;
        case ASTNode::ForStmt:
            checkForStmt(static_cast<ForStmtNode*>(node));
            break;
        case ASTNode::SwitchStmt:
            checkSwitchStmt(static_cast<SwitchStmtNode*>(node));
            break;
        case ASTNode::ReturnStmt:
            checkReturnStmt(static_cast<ReturnStmtNode*>(node));
            break;
        case ASTNode::AssignStmt:
            checkAssignStmt(static_cast<AssignStmtNode*>(node));
            break;
        case ASTNode::IndexAssignStmt:
            checkIndexAssignStmt(static_cast<IndexAssignStmtNode*>(node));
            break;
        case ASTNode::BreakStmt:
            checkBreakStmt(static_cast<BreakStmtNode*>(node));
            break;
        case ASTNode::ContinueStmt:
            checkContinueStmt(static_cast<ContinueStmtNode*>(node));
            break;
        case ASTNode::ExprStmt:
            checkExprStmt(static_cast<ExprStmtNode*>(node));
            break;
        case ASTNode::TypeAliasDecl:
            // Already processed during registration
            break;
        case ASTNode::ConstraintDecl:
            // Already processed during registration
            break;
        default:
            error(node->loc, "Unexpected node in type checker");
            break;
    }
}

} // namespace ts

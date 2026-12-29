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
//  builtins.cpp
//  lang
//
//  Template resolvers, container builtins, and registration
//

#include "builtins_internal.hpp"
#include "disassemble.hpp"
#include "tracing_gc.hpp"
#include "persistent_vector.hpp"
#include "persistent_map.hpp"
#include "pretty_print.hpp"
#include "value_serialize.hpp"

namespace ts {

// Forward declarations for persistent-collection runtime builtins (defined
// further down). The Array/List/Map resolvers above reference these when an
// argument is a persistent vector (#[T]) or persistent map (#[K:V]).
static void builtin_length_pvec(VM& vm, u16 dst, u16, u16 ab);
static void builtin_length_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_isEmpty_pvec(VM& vm, u16 dst, u16, u16 ab);
static void builtin_isEmpty_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_push_pvec(VM& vm, u16 dst, u16, u16 ab);
static void builtin_put_at_pvec(VM& vm, u16 dst, u16, u16 ab);
static void builtin_get_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_get_pmap_default(VM& vm, u16 dst, u16, u16 ab);
static void builtin_put_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_remove_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_contains_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_keys_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_values_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_merge_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_to_pvec(VM& vm, u16 dst, u16, u16 ab);
static void builtin_pvec_to_array(VM& vm, u16 dst, u16, u16 ab);
static void builtin_to_pmap(VM& vm, u16 dst, u16, u16 ab);
static void builtin_pmap_to_map(VM& vm, u16 dst, u16, u16 ab);
static void builtin_map_pvec(VM& vm, u16 dst, u16, u16 ab);
static void builtin_filter_pvec(VM& vm, u16 dst, u16, u16 ab);
static void builtin_fold_pvec(VM& vm, u16 dst, u16, u16 ab);

// ============================================================================
// Template resolvers for Array/List operations
// ============================================================================

// --- Resolvers for [T] -> [T] unary ops ---
#define RESOLVE_ARRAY_UNARY(fname, cfun) \
static bool resolve_##fname(Compiler& compiler, const std::vector<Type*>& args, \
    std::vector<Type*>& pt, Type*& rt, CFun& cf) { \
    if (args.size() != 1) return false; \
    auto* at = dynamic_cast<ArrayType*>(args[0]); \
    if (!at) return false; \
    pt = {at}; rt = at; cf = cfun; return true; \
}

RESOLVE_ARRAY_UNARY(reverse_a, builtin_reverse_array)
RESOLVE_ARRAY_UNARY(pop_a, builtin_pop_array)
RESOLVE_ARRAY_UNARY(muss_a, builtin_muss_array)
#undef RESOLVE_ARRAY_UNARY

// pick: [T] -> T  (choose a random element)
static bool resolve_pick(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at) return false;
    pt = {at}; rt = at->elemType_; cf = builtin_pick_array; return true;
}

// picks: [T] -> List<T>  or  ([T], Int) -> [T]
static bool resolve_picks(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() == 1) {
        auto* at = dynamic_cast<ArrayType*>(args[0]);
        if (!at) return false;
        pt = {at}; rt = compiler.listType(at->elemType_); cf = builtin_picks_list; return true;
    }
    if (args.size() == 2) {
        auto* at = dynamic_cast<ArrayType*>(args[0]);
        if (!at || args[1] != compiler.intType()) return false;
        pt = {at, compiler.intType()}; rt = at; cf = builtin_picks_array; return true;
    }
    return false;
}

// sort: ([Int|Float|String]) or ([T], (T,T)->Bool)
static bool resolve_sort(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() == 1) {
        auto* at = dynamic_cast<ArrayType*>(args[0]);
        if (!at) return false;
        Type* et = at->elemType_;
        if (et == compiler.intType()) cf = builtin_sort_int_array;
        else if (et == compiler.floatType()) cf = builtin_sort_float_array;
        else if (et == compiler.stringType()) cf = builtin_sort_string_array;
        else return false;
        pt = {at}; rt = at; return true;
    }
    if (args.size() == 2) {
        auto* at = dynamic_cast<ArrayType*>(args[0]);
        if (!at) return false;
        auto* ft = dynamic_cast<FunctionType*>(args[1]);
        if (!ft || ft->argTypes_.size() != 2) return false;
        Type* et = at->elemType_;
        if (ft->argTypes_[0] != et || ft->argTypes_[1] != et) return false;
        if (ft->returnType_ != compiler.boolType()) return false;
        pt = {at, args[1]}; rt = at; cf = builtin_sort_by_array; return true;
    }
    return false;
}

// grade: ([T], (T,T)->Bool) -> [Int]
static bool resolve_grade(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[1]);
    if (!ft || ft->argTypes_.size() != 2) return false;
    Type* et = at->elemType_;
    if (ft->argTypes_[0] != et || ft->argTypes_[1] != et) return false;
    if (ft->returnType_ != compiler.boolType()) return false;
    pt = {at, args[1]}; rt = compiler.arrayType(compiler.intType());
    cf = builtin_grade_array; return true;
}

// push: [T], T -> [T]
static bool resolve_push(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    if (auto* pv = dynamic_cast<PersistentVectorType*>(args[0])) {
        if (args[1] != pv->elemType_) return false;
        pt = {pv, pv->elemType_}; rt = pv; cf = builtin_push_pvec; return true;
    }
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at || args[1] != at->elemType_) return false;
    pt = {at, at->elemType_}; rt = at; cf = builtin_push_array; return true;
}

// push!: [T], T -> [T]  -- mutating; returns the same array
static bool resolve_push_bang(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at || args[1] != at->elemType_) return false;
    pt = {at, at->elemType_}; rt = at; cf = builtin_push_bang_array; return true;
}

// pop!: [T] -> T  -- mutating; returns popped element
static bool resolve_pop_bang(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at) return false;
    pt = {at}; rt = at->elemType_; cf = builtin_pop_bang_array; return true;
}

// append!: [T], [T] | List<T> -> [T]  -- mutating; appends every element of
// the source to the destination array (the mutating analogue of `$`)
static bool resolve_append_bang(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 2) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at) return false;
    if (auto* st = dynamic_cast<ArrayType*>(args[1]); st && st->elemType_ == at->elemType_) {
        pt = {at, st}; rt = at; cf = builtin_append_bang_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[1]); lt && lt->elemType_ == at->elemType_) {
        pt = {at, lt}; rt = at; cf = builtin_append_bang_array_list; return true;
    }
    return false;
}

// insert!: Set<T>, T -> Set<T>  -- mutating; returns same set
static bool resolve_insert_bang_set(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf);

// pop!: Set<T> -> T  -- mutating; returns popped element
static bool resolve_pop_bang_set(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf);

// copy: container -> container  -- shallow copy
static bool resolve_copy(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf);

// --- [T], Int -> [T] ---
#define RESOLVE_ARRAY_INT(fname, cfun_a, cfun_l) \
static bool resolve_##fname(Compiler& compiler, const std::vector<Type*>& args, \
    std::vector<Type*>& pt, Type*& rt, CFun& cf) { \
    if (args.size() != 2 || args[1] != compiler.intType()) return false; \
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) { \
        pt = {at, compiler.intType()}; rt = at; cf = cfun_a; return true; \
    } \
    if (auto* lt = dynamic_cast<ListType*>(args[0])) { \
        pt = {lt, compiler.intType()}; rt = lt; cf = cfun_l; return true; \
    } \
    return false; \
}

RESOLVE_ARRAY_INT(take, builtin_take_array, builtin_take_list)
RESOLVE_ARRAY_INT(drop, builtin_drop_array, builtin_drop_list)
RESOLVE_ARRAY_INT(stride, builtin_stride_array, builtin_stride_list)
#undef RESOLVE_ARRAY_INT

// stutter: ([T], Int) / (List<T>, Int) repeat every element n times, plus
// the per-element overload ([T], [Int]) where element i repeats counts[i]
// times (counts index cyclically, like ordinary array indexing).
static bool resolve_stutter(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (args[1] == compiler.intType()) {
            pt = {at, compiler.intType()}; rt = at; cf = builtin_stutter_array; return true;
        }
        if (auto* ct = dynamic_cast<ArrayType*>(args[1]); ct && ct->elemType_ == compiler.intType()) {
            pt = {at, ct}; rt = at; cf = builtin_stutter_counts_array; return true;
        }
        return false;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (args[1] != compiler.intType()) return false;
        pt = {lt, compiler.intType()}; rt = lt; cf = builtin_stutter_list; return true;
    }
    return false;
}

// repeat: (T, Int) -> [T]
static bool resolve_repeat(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2 || args[1] != compiler.intType()) return false;
    Type* et = args[0];
    pt = {et, compiler.intType()};
    rt = compiler.arrayType(et);
    if (et == compiler.intType())         cf = builtin_repeat_int;
    else if (et == compiler.floatType())  cf = builtin_repeat_float;
    else if (et == compiler.boolType())   cf = builtin_repeat_bool;
    else if (et == compiler.symbolType()) cf = builtin_repeat_symbol;
    else                                  cf = builtin_repeat_obj;
    return true;
}

// cat: ([T], [T]) -> [T]  or  (List[T], List[T]) -> List[T]
static bool resolve_cat(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (args[1] != at) return false;
        pt = {at, at}; rt = at; cf = builtin_cat_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (args[1] != lt) return false;
        pt = {lt, lt}; rt = lt; cf = builtin_cat_list; return true;
    }
    return false;
}

// join([String]) / join([String], sep String) -> String
// Concatenates string elements with an optional separator. Sizes the result
// up front so the whole join is two passes and one allocation.
static void joinStringsImpl(VM& vm, u16 dst, u16 ab, StringObj* sep) {
    auto* arr = static_cast<ObjArray*>(vm.reg(ab).o);
    size_t n = arr ? arr->size() : 0;

    size_t total = 0;
    for (size_t i = 0; i < n; ++i) {
        if (auto* s = static_cast<StringObj*>(arr->get(i))) total += s->s.size();
    }
    if (sep && n > 1) total += sep->s.size() * (n - 1);

    auto* result = new StringObj();
    result->s.reserve(total);
    for (size_t i = 0; i < n; ++i) {
        if (sep && i > 0) result->s.append(sep->s.data(), sep->s.size());
        if (auto* s = static_cast<StringObj*>(arr->get(i))) result->s.append(s->s.data(), s->s.size());
    }
    registerNewObj(result);
    vm.reg(dst).o = result;
}

static void builtin_join_strings(VM& vm, u16 dst, u16, u16 ab) {
    joinStringsImpl(vm, dst, ab, nullptr);
}

static void builtin_join_strings_sep(VM& vm, u16 dst, u16, u16 ab) {
    joinStringsImpl(vm, dst, ab, static_cast<StringObj*>(vm.reg(ab + 1).o));
}

// join/flatten: [[T]] -> [T]  or  List<List<T>> -> List<T>
// join([String]) / join(List<String>) -> String -- for strings, one-level
// flatten means concatenation. join(coll, sep) is a convenience overload for
// both container kinds; the String branches only fire when the ELEMENT type
// is String, so they can never hide a nested-collection flatten ([[String]]
// takes the [[T]] path).
static bool resolve_join(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.empty()) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (at->elemType_ == compiler.stringType()) {
            if (args.size() == 1) {
                pt = {at}; rt = compiler.stringType();
                cf = builtin_join_strings; return true;
            }
            if (args.size() == 2 && args[1] == compiler.stringType()) {
                pt = {at, compiler.stringType()}; rt = compiler.stringType();
                cf = builtin_join_strings_sep; return true;
            }
            return false;
        }
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (lt->elemType_ == compiler.stringType()) {
            if (args.size() == 1) {
                pt = {lt}; rt = compiler.stringType();
                cf = builtin_join_strings_list; return true;
            }
            if (args.size() == 2 && args[1] == compiler.stringType()) {
                pt = {lt, compiler.stringType()}; rt = compiler.stringType();
                cf = builtin_join_strings_sep_list; return true;
            }
            return false;
        }
    }
    if (args.size() != 1) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (dynamic_cast<ArrayType*>(at->elemType_)) {
            pt = {at}; rt = compiler.arrayType(static_cast<ArrayType*>(at->elemType_)->elemType_);
            cf = builtin_join_array; return true;
        }
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (dynamic_cast<ListType*>(lt->elemType_)) {
            pt = {lt}; rt = static_cast<ListType*>(lt->elemType_);
            cf = builtin_join_list; return true;
        }
    }
    return false;
}

static bool resolve_flatten(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    // Array: unwrap all Array layers to find leaf type
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        Type* leaf = at->elemType_;
        bool nested = false;
        while (auto* inner = dynamic_cast<ArrayType*>(leaf)) {
            leaf = inner->elemType_; nested = true;
        }
        if (!nested) return false;
        pt = {at}; rt = compiler.arrayType(leaf);
        cf = builtin_flatten_array; return true;
    }
    // List: unwrap all List layers to find leaf type
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        Type* leaf = lt->elemType_;
        bool nested = false;
        while (auto* inner = dynamic_cast<ListType*>(leaf)) {
            leaf = inner->elemType_; nested = true;
        }
        if (!nested) return false;
        pt = {lt}; rt = compiler.listType(leaf);
        cf = builtin_flatten_list; return true;
    }
    return false;
}

// toList: [T] -> List<T>
static bool resolve_toList_array(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at) return false;
    pt = {at}; rt = compiler.listType(at->elemType_); cf = builtin_toList_array; return true;
}

// toList: Coroutine[T] -> List[T]
static bool resolve_toList_coroutine(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* ct = dynamic_cast<CoroutineType*>(args[0]);
    if (!ct) return false;
    pt = {ct}; rt = compiler.listType(ct->yieldType_); cf = builtin_toList_coroutine; return true;
}

// codePoints: String -> List[Int]
static bool resolve_codePoints(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1 || args[0] != compiler.stringType()) return false;
    pt = {compiler.stringType()}; rt = compiler.listType(compiler.intType()); cf = builtin_codePoints; return true;
}

// collect: (List<T>, Int) -> [T]
static bool resolve_collect(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2 || args[1] != compiler.intType()) return false;
    auto* lt = dynamic_cast<ListType*>(args[0]);
    if (!lt) return false;
    pt = {lt, compiler.intType()}; rt = compiler.arrayType(lt->elemType_); cf = builtin_collect; return true;
}

// --- HOF resolvers ---

// map: ([T], (T)->U) -> [U]  or  (List<T>, (T)->U) -> List<U>
static bool resolve_map(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[1]);
    if (!ft || ft->argTypes_.size() != 1) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (ft->argTypes_[0] != at->elemType_) return false;
        pt = {at, args[1]}; rt = compiler.arrayType(ft->returnType_);
        cf = builtin_map_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (ft->argTypes_[0] != lt->elemType_) return false;
        pt = {lt, args[1]}; rt = compiler.listType(ft->returnType_);
        cf = builtin_map_list; return true;
    }
    if (auto* pv = dynamic_cast<PersistentVectorType*>(args[0])) {
        if (ft->argTypes_[0] != pv->elemType_) return false;
        pt = {pv, args[1]}; rt = compiler.persistentVectorType(ft->returnType_);
        cf = builtin_map_pvec; return true;
    }
    return false;
}

// filter: ([T], (T)->Bool) -> [T]  or  (List<T>, (T)->Bool) -> List<T>
static bool resolve_filter(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[1]);
    if (!ft || ft->argTypes_.size() != 1 || ft->returnType_ != compiler.boolType()) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (ft->argTypes_[0] != at->elemType_) return false;
        pt = {at, args[1]}; rt = at; cf = builtin_filter_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (ft->argTypes_[0] != lt->elemType_) return false;
        pt = {lt, args[1]}; rt = lt; cf = builtin_filter_list; return true;
    }
    if (auto* pv = dynamic_cast<PersistentVectorType*>(args[0])) {
        if (ft->argTypes_[0] != pv->elemType_) return false;
        pt = {pv, args[1]}; rt = pv; cf = builtin_filter_pvec; return true;
    }
    return false;
}

// fold: ([T], U, (U,T)->U) -> U  or  (List<T>, U, (U,T)->U) -> U
static bool resolve_fold(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 3) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[2]);
    if (!ft || ft->argTypes_.size() != 2) return false;
    if (ft->argTypes_[0] != args[1] || ft->returnType_ != args[1]) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (ft->argTypes_[1] != at->elemType_) return false;
        pt = {at, args[1], args[2]}; rt = args[1]; cf = builtin_fold_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (ft->argTypes_[1] != lt->elemType_) return false;
        pt = {lt, args[1], args[2]}; rt = args[1]; cf = builtin_fold_list; return true;
    }
    if (auto* pv = dynamic_cast<PersistentVectorType*>(args[0])) {
        if (ft->argTypes_[1] != pv->elemType_) return false;
        pt = {pv, args[1], args[2]}; rt = args[1]; cf = builtin_fold_pvec; return true;
    }
    return false;
}

// scan: ([T], U, (U,T)->U) -> [U]  or  (List<T>, U, (U,T)->U) -> List<U>
static bool resolve_scan(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 3) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[2]);
    if (!ft || ft->argTypes_.size() != 2) return false;
    if (ft->argTypes_[0] != args[1] || ft->returnType_ != args[1]) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (ft->argTypes_[1] != at->elemType_) return false;
        pt = {at, args[1], args[2]}; rt = compiler.arrayType(args[1]);
        cf = builtin_scan_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (ft->argTypes_[1] != lt->elemType_) return false;
        pt = {lt, args[1], args[2]}; rt = compiler.listType(args[1]);
        cf = builtin_scan_list; return true;
    }
    return false;
}

// fold1: ([T], (T,T)->T) -> T  or  (List<T>, (T,T)->T) -> T
static bool resolve_fold1(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[1]);
    if (!ft || ft->argTypes_.size() != 2) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        Type* et = at->elemType_;
        if (ft->argTypes_[0] != et || ft->argTypes_[1] != et || ft->returnType_ != et) return false;
        pt = {at, args[1]}; rt = et; cf = builtin_fold1_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        Type* et = lt->elemType_;
        if (ft->argTypes_[0] != et || ft->argTypes_[1] != et || ft->returnType_ != et) return false;
        pt = {lt, args[1]}; rt = et; cf = builtin_fold1_list; return true;
    }
    return false;
}

// scan1: ([T], (T,T)->T) -> [T]  or  (List<T>, (T,T)->T) -> List<T>
static bool resolve_scan1(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[1]);
    if (!ft || ft->argTypes_.size() != 2) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        Type* et = at->elemType_;
        if (ft->argTypes_[0] != et || ft->argTypes_[1] != et || ft->returnType_ != et) return false;
        pt = {at, args[1]}; rt = at; cf = builtin_scan1_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        Type* et = lt->elemType_;
        if (ft->argTypes_[0] != et || ft->argTypes_[1] != et || ft->returnType_ != et) return false;
        pt = {lt, args[1]}; rt = lt; cf = builtin_scan1_list; return true;
    }
    return false;
}

// iter: (T, (T)->T) -> List[T]
static bool resolve_iter(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[1]);
    if (!ft || ft->argTypes_.size() != 1) return false;
    Type* t = args[0];
    if (ft->argTypes_[0] != t || ft->returnType_ != t) return false;
    pt = {t, args[1]};
    rt = compiler.listType(t);
    cf = builtin_iter;
    return true;
}

// find: ([T], (T)->Bool) -> Int  or  (List<T>, (T)->Bool) -> Int
static bool resolve_find(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[1]);
    if (!ft || ft->argTypes_.size() != 1 || ft->returnType_ != compiler.boolType()) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (ft->argTypes_[0] != at->elemType_) return false;
        pt = {at, args[1]}; rt = compiler.intType(); cf = builtin_find_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (ft->argTypes_[0] != lt->elemType_) return false;
        pt = {lt, args[1]}; rt = compiler.intType(); cf = builtin_find_list; return true;
    }
    return false;
}

// takeWhile/dropWhile: ([T], (T)->Bool) -> [T]  or  (List<T>, (T)->Bool) -> List<T>
#define RESOLVE_PREDICATE_OP(fname, cfun_a, cfun_l) \
static bool resolve_##fname(Compiler& compiler, const std::vector<Type*>& args, \
    std::vector<Type*>& pt, Type*& rt, CFun& cf) { \
    if (args.size() != 2) return false; \
    auto* ft = dynamic_cast<FunctionType*>(args[1]); \
    if (!ft || ft->argTypes_.size() != 1 || ft->returnType_ != compiler.boolType()) return false; \
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) { \
        if (ft->argTypes_[0] != at->elemType_) return false; \
        pt = {at, args[1]}; rt = at; cf = cfun_a; return true; \
    } \
    if (auto* lt = dynamic_cast<ListType*>(args[0])) { \
        if (ft->argTypes_[0] != lt->elemType_) return false; \
        pt = {lt, args[1]}; rt = lt; cf = cfun_l; return true; \
    } \
    return false; \
}
RESOLVE_PREDICATE_OP(takeWhile, builtin_takeWhile_array, builtin_takeWhile_list)
RESOLVE_PREDICATE_OP(dropWhile, builtin_dropWhile_array, builtin_dropWhile_list)
#undef RESOLVE_PREDICATE_OP

// zip: ([T], [U]) -> [(T,U)]  or  (List<T>, List<U>) -> List<(T,U)>
static bool resolve_zip(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    if (auto* atA = dynamic_cast<ArrayType*>(args[0])) {
        auto* atB = dynamic_cast<ArrayType*>(args[1]);
        if (!atB) return false;
        auto alloc = rt::STLAllocator<Type*>{nullptr};
        Vec<Type*> fields{alloc}; fields.push_back(atA->elemType_); fields.push_back(atB->elemType_);
        auto* tt = compiler.tupleType(fields);
        pt = {atA, atB}; rt = compiler.arrayType(tt); cf = builtin_zip_array; return true;
    }
    if (auto* ltA = dynamic_cast<ListType*>(args[0])) {
        auto* ltB = dynamic_cast<ListType*>(args[1]);
        if (!ltB) return false;
        auto alloc = rt::STLAllocator<Type*>{nullptr};
        Vec<Type*> fields{alloc}; fields.push_back(ltA->elemType_); fields.push_back(ltB->elemType_);
        auto* tt = compiler.tupleType(fields);
        pt = {ltA, ltB}; rt = compiler.listType(tt); cf = builtin_zip_list; return true;
    }
    return false;
}

// enumerate: [T] -> [(Int,T)]  or  List<T> -> List<(Int,T)>
static bool resolve_enumerate(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto alloc = rt::STLAllocator<Type*>{nullptr};
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        Vec<Type*> fields{alloc}; fields.push_back(compiler.intType()); fields.push_back(at->elemType_);
        auto* tt = compiler.tupleType(fields);
        pt = {at}; rt = compiler.arrayType(tt); cf = builtin_enumerate_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        Vec<Type*> fields{alloc}; fields.push_back(compiler.intType()); fields.push_back(lt->elemType_);
        auto* tt = compiler.tupleType(fields);
        pt = {lt}; rt = compiler.listType(tt); cf = builtin_enumerate_list; return true;
    }
    return false;
}

// cyc: List[T] -> List[T]
static bool resolve_cyc(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* lt = dynamic_cast<ListType*>(args[0]);
    if (!lt) return false;
    pt = {lt}; rt = lt; cf = builtin_cyc_list; return true;
}

// ncyc: List[T], Int -> List[T]  or  [T], Int -> [T]
static bool resolve_ncyc(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2 || args[1] != compiler.intType()) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        pt = {at, compiler.intType()}; rt = at; cf = builtin_ncyc_array; return true;
    }
    auto* lt = dynamic_cast<ListType*>(args[0]);
    if (!lt) return false;
    pt = {lt, compiler.intType()}; rt = lt; cf = builtin_ncyc_list; return true;
}

// sum/product over [Int]/[Float]/[Fraction]/[Complex] and the List forms;
// the result type is the element type.
#define RESOLVE_NUMERIC_REDUCE(fname, cf_ai, cf_af, cf_afr, cf_ac, cf_li, cf_lf, cf_lfr, cf_lc) \
static bool resolve_##fname(Compiler& compiler, const std::vector<Type*>& args, \
    std::vector<Type*>& pt, Type*& rt, CFun& cf) { \
    if (args.size() != 1) return false; \
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) { \
        if (at->elemType_ == compiler.intType())      { pt = {at}; rt = at->elemType_; cf = cf_ai;  return true; } \
        if (at->elemType_ == compiler.floatType())    { pt = {at}; rt = at->elemType_; cf = cf_af;  return true; } \
        if (at->elemType_ == compiler.fractionType()) { pt = {at}; rt = at->elemType_; cf = cf_afr; return true; } \
        if (at->elemType_ == compiler.complexType())  { pt = {at}; rt = at->elemType_; cf = cf_ac;  return true; } \
        return false; \
    } \
    if (auto* lt = dynamic_cast<ListType*>(args[0])) { \
        if (lt->elemType_ == compiler.intType())      { pt = {lt}; rt = lt->elemType_; cf = cf_li;  return true; } \
        if (lt->elemType_ == compiler.floatType())    { pt = {lt}; rt = lt->elemType_; cf = cf_lf;  return true; } \
        if (lt->elemType_ == compiler.fractionType()) { pt = {lt}; rt = lt->elemType_; cf = cf_lfr; return true; } \
        if (lt->elemType_ == compiler.complexType())  { pt = {lt}; rt = lt->elemType_; cf = cf_lc;  return true; } \
    } \
    return false; \
}
RESOLVE_NUMERIC_REDUCE(sum,
    builtin_sum_int_array, builtin_sum_float_array,
    builtin_sum_fraction_array, builtin_sum_complex_array,
    builtin_sum_int_list, builtin_sum_float_list,
    builtin_sum_fraction_list, builtin_sum_complex_list)
RESOLVE_NUMERIC_REDUCE(product,
    builtin_product_int_array, builtin_product_float_array,
    builtin_product_fraction_array, builtin_product_complex_array,
    builtin_product_int_list, builtin_product_float_list,
    builtin_product_fraction_list, builtin_product_complex_list)
#undef RESOLVE_NUMERIC_REDUCE

// min/max reductions: [Int] | [Float] | [String] | the List forms -> element.
// (The two-arg scalar min/max overloads are registered separately in
// builtins_math.cpp; these single-arg forms coexist with them.)
#define RESOLVE_MINMAX_REDUCE(fname, cf_ai, cf_af, cf_afr, cf_as, cf_li, cf_lf, cf_lfr, cf_ls) \
static bool resolve_##fname(Compiler& compiler, const std::vector<Type*>& args, \
    std::vector<Type*>& pt, Type*& rt, CFun& cf) { \
    if (args.size() != 1) return false; \
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) { \
        if (at->elemType_ == compiler.intType())      { pt = {at}; rt = at->elemType_; cf = cf_ai;  return true; } \
        if (at->elemType_ == compiler.floatType())    { pt = {at}; rt = at->elemType_; cf = cf_af;  return true; } \
        if (at->elemType_ == compiler.fractionType()) { pt = {at}; rt = at->elemType_; cf = cf_afr; return true; } \
        if (at->elemType_ == compiler.stringType())   { pt = {at}; rt = at->elemType_; cf = cf_as;  return true; } \
        return false; \
    } \
    if (auto* lt = dynamic_cast<ListType*>(args[0])) { \
        if (lt->elemType_ == compiler.intType())      { pt = {lt}; rt = lt->elemType_; cf = cf_li;  return true; } \
        if (lt->elemType_ == compiler.floatType())    { pt = {lt}; rt = lt->elemType_; cf = cf_lf;  return true; } \
        if (lt->elemType_ == compiler.fractionType()) { pt = {lt}; rt = lt->elemType_; cf = cf_lfr; return true; } \
        if (lt->elemType_ == compiler.stringType())   { pt = {lt}; rt = lt->elemType_; cf = cf_ls;  return true; } \
    } \
    return false; \
}
RESOLVE_MINMAX_REDUCE(min_reduce,
    builtin_min_int_array, builtin_min_float_array, builtin_min_fraction_array, builtin_min_string_array,
    builtin_min_int_list, builtin_min_float_list, builtin_min_fraction_list, builtin_min_string_list)
RESOLVE_MINMAX_REDUCE(max_reduce,
    builtin_max_int_array, builtin_max_float_array, builtin_max_fraction_array, builtin_max_string_array,
    builtin_max_int_list, builtin_max_float_list, builtin_max_fraction_list, builtin_max_string_list)
#undef RESOLVE_MINMAX_REDUCE

// Running reductions: sums / products / mins / maxs. The result has the
// input's shape; the List forms are lazy (one RunningListGen builtin per op
// covers every element flavor). Complex is unordered, so mins/maxs pass
// nullptr for it and reject.
#define RESOLVE_RUNNING(fname, cf_ai, cf_af, cf_afr, cf_ac, cf_l, allowComplex) \
static bool resolve_##fname(Compiler& compiler, const std::vector<Type*>& args, \
    std::vector<Type*>& pt, Type*& rt, CFun& cf) { \
    if (args.size() != 1) return false; \
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) { \
        if (at->elemType_ == compiler.intType())      { pt = {at}; rt = at; cf = cf_ai;  return true; } \
        if (at->elemType_ == compiler.floatType())    { pt = {at}; rt = at; cf = cf_af;  return true; } \
        if (at->elemType_ == compiler.fractionType()) { pt = {at}; rt = at; cf = cf_afr; return true; } \
        if (allowComplex && at->elemType_ == compiler.complexType()) { pt = {at}; rt = at; cf = cf_ac; return true; } \
        return false; \
    } \
    if (auto* lt = dynamic_cast<ListType*>(args[0])) { \
        if (lt->elemType_ == compiler.intType() || lt->elemType_ == compiler.floatType() \
            || lt->elemType_ == compiler.fractionType() \
            || (allowComplex && lt->elemType_ == compiler.complexType())) { \
            pt = {lt}; rt = lt; cf = cf_l; return true; \
        } \
    } \
    return false; \
}
RESOLVE_RUNNING(sums, builtin_sums_int_array, builtin_sums_float_array,
                builtin_sums_fraction_array, builtin_sums_complex_array,
                builtin_sums_list, true)
RESOLVE_RUNNING(products, builtin_products_int_array, builtin_products_float_array,
                builtin_products_fraction_array, builtin_products_complex_array,
                builtin_products_list, true)
RESOLVE_RUNNING(mins, builtin_mins_int_array, builtin_mins_float_array,
                builtin_mins_fraction_array, nullptr,
                builtin_mins_list, false)
RESOLVE_RUNNING(maxs, builtin_maxs_int_array, builtin_maxs_float_array,
                builtin_maxs_fraction_array, nullptr,
                builtin_maxs_list, false)
#undef RESOLVE_RUNNING

// mean: [Int] | [Float] | List<Int> | List<Float> -> Float
static bool resolve_mean(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    rt = compiler.floatType();
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (at->elemType_ == compiler.intType())   { pt = {at}; cf = builtin_mean_int_array;   return true; }
        if (at->elemType_ == compiler.floatType()) { pt = {at}; cf = builtin_mean_float_array; return true; }
        return false;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (lt->elemType_ == compiler.intType())   { pt = {lt}; cf = builtin_mean_int_list;   return true; }
        if (lt->elemType_ == compiler.floatType()) { pt = {lt}; cf = builtin_mean_float_list; return true; }
    }
    return false;
}

// any/all: ([T], (T)->Bool) -> Bool  |  (List<T>, (T)->Bool) -> Bool
//          [Bool] -> Bool            |  List<Bool> -> Bool
#define RESOLVE_ANY_ALL(fname, cf_bool_a, cf_bool_l, cf_pred_a, cf_pred_l) \
static bool resolve_##fname(Compiler& compiler, const std::vector<Type*>& args, \
    std::vector<Type*>& pt, Type*& rt, CFun& cf) { \
    rt = compiler.boolType(); \
    if (args.size() == 1) { \
        if (auto* at = dynamic_cast<ArrayType*>(args[0]); at && at->elemType_ == compiler.boolType()) { \
            pt = {at}; cf = cf_bool_a; return true; \
        } \
        if (auto* lt = dynamic_cast<ListType*>(args[0]); lt && lt->elemType_ == compiler.boolType()) { \
            pt = {lt}; cf = cf_bool_l; return true; \
        } \
        return false; \
    } \
    if (args.size() != 2) return false; \
    auto* ft = dynamic_cast<FunctionType*>(args[1]); \
    if (!ft || ft->argTypes_.size() != 1 || ft->returnType_ != compiler.boolType()) return false; \
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) { \
        if (ft->argTypes_[0] != at->elemType_) return false; \
        pt = {at, args[1]}; cf = cf_pred_a; return true; \
    } \
    if (auto* lt = dynamic_cast<ListType*>(args[0])) { \
        if (ft->argTypes_[0] != lt->elemType_) return false; \
        pt = {lt, args[1]}; cf = cf_pred_l; return true; \
    } \
    return false; \
}
RESOLVE_ANY_ALL(any, builtin_any_bool_array, builtin_any_bool_list,
                builtin_any_array, builtin_any_list)
RESOLVE_ANY_ALL(all, builtin_all_bool_array, builtin_all_bool_list,
                builtin_all_array, builtin_all_list)
#undef RESOLVE_ANY_ALL

// clump: [T], Int -> [[T]]
static bool resolve_clump(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2 || args[1] != compiler.intType()) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at) return false;
    pt = {at, compiler.intType()}; rt = compiler.arrayType(at); cf = builtin_clump_array;
    return true;
}

// toSet: [T] | List<T> -> Set<T>
static bool resolve_toSet(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        pt = {at}; rt = compiler.setType(at->elemType_); cf = builtin_toSet_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        pt = {lt}; rt = compiler.setType(lt->elemType_); cf = builtin_toSet_list; return true;
    }
    return false;
}

// fromCodePoints: [Int] | List<Int> -> String  (inverse of codePoints)
static bool resolve_fromCodePoints(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    rt = compiler.stringType();
    if (auto* at = dynamic_cast<ArrayType*>(args[0]); at && at->elemType_ == compiler.intType()) {
        pt = {at}; cf = builtin_fromCodePoints_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0]); lt && lt->elemType_ == compiler.intType()) {
        pt = {lt}; cf = builtin_fromCodePoints_list; return true;
    }
    return false;
}

// hang: List[T] -> List[T]
static bool resolve_hang(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* lt = dynamic_cast<ListType*>(args[0]);
    if (!lt) return false;
    pt = {lt}; rt = lt; cf = builtin_hang_list; return true;
}

// head: List[T] -> T
static bool resolve_head(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* lt = dynamic_cast<ListType*>(args[0]);
    if (!lt) return false;
    pt = {lt}; rt = lt->elemType_; cf = builtin_head_list; return true;
}

// tail: List[T] -> List[T]
static bool resolve_tail(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* lt = dynamic_cast<ListType*>(args[0]);
    if (!lt) return false;
    pt = {lt}; rt = lt; cf = builtin_tail_list; return true;
}

// cons: (T, List[T]) -> List[T]
static bool resolve_cons(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* lt = dynamic_cast<ListType*>(args[1]);
    if (!lt) return false;
    if (args[0] != lt->elemType_) return false;
    pt = {lt->elemType_, lt}; rt = lt;
    // Dispatch to per-type variant so cons works even when the list is nil
    if (lt->elemType_ == compiler.intType())         cf = builtin_cons_list_int;
    else if (lt->elemType_ == compiler.floatType())   cf = builtin_cons_list_float;
    else if (lt->elemType_ == compiler.boolType())    cf = builtin_cons_list_bool;
    else if (lt->elemType_ == compiler.symbolType())  cf = builtin_cons_list_symbol;
    else                                              cf = builtin_cons_list_obj;
    return true;
}

// isNil: List[T] -> Bool
static bool resolve_isNil(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* lt = dynamic_cast<ListType*>(args[0]);
    if (!lt) return false;
    pt = {lt}; rt = compiler.boolType(); cf = builtin_isNil_list; return true;
}

// notNil: List[T] -> Bool
static bool resolve_notNil(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* lt = dynamic_cast<ListType*>(args[0]);
    if (!lt) return false;
    pt = {lt}; rt = compiler.boolType(); cf = builtin_notNil_list; return true;
}

// ============================================================================
// Map builtins
// ============================================================================

// Phase 4g.11: Map/Set builtins use the new flat-hash-table API and accept
// inline-composite keys/values as multi-Word slots (acceptsInlineArgs=true).
// Arg register layout: [map, key0..key{ks-1}, val0..val{vs-1}] etc.

// length: [K:V] -> Int
static void builtin_length_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    vm.reg(dst).i = (i64)map->size();
}

// isEmpty: [K:V] -> Bool
static void builtin_isEmpty_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    vm.reg(dst).i = map->empty() ? 1 : 0;
}

// get: [K:V], K -> Option<V>
//
// Phase 4g.11: with acceptsInlineArgs=true, the Option<V> return slot is
// either Inline (multi-word: discriminant + payload) or NullablePtrEnum
// (single nullable Obj*). Write directly into the multi-word slot instead
// of materializing a heap Enum*.
static void builtin_get_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(map->type_);
    Type* vt = mt->valueType_;
    auto* optType = vm.optionType(vt);
    Word const* keyPtr = &vm.reg((u16)(ab + 1));
    u32 slot = map->findSlot(keyPtr);
    bool found = (slot != map->capacity());

    if (optType->repr_ == Type::Repr::NullablePtrEnum) {
        if (found) {
            Obj* o = map->slotVal(slot)[0].o;
            vm.reg(dst).o = o;
        } else {
            vm.reg(dst).o = nullptr;
        }
        return;
    }
    if (optType->repr_ == Type::Repr::Inline) {
        if (found) {
            vm.reg(dst).i = 0;  // which_ = some
            Word const* v = map->slotVal(slot);
            for (u32 i = 0; i < map->valueStride_; ++i) {
                vm.reg((u16)(dst + 1 + i)) = v[i];
            }
        } else {
            vm.reg(dst).i = 1;  // which_ = none
            for (u32 i = 0; i < map->valueStride_; ++i) {
                vm.reg((u16)(dst + 1 + i)).i = 0;
            }
        }
        return;
    }
    // Fallback: heap Enum* with native multi-word payload.
    auto* e = Enum::create(optType, found ? 0 : 1);
    if (found) {
        Word const* src = map->slotVal(slot);
        u32 sw = (vt && vt->sizeWords_ > 0) ? vt->sizeWords_ : 1;
        for (u32 i = 0; i < sw; ++i) e->v[i] = src[i];
    }
    vm.reg(dst).o = e;
}

// get: [K:V], K, V -> V  (with default)
static void builtin_get_map_default(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    u32 kS = map->keyStride_;
    u32 vS = map->valueStride_;
    Word const* keyPtr = &vm.reg((u16)(ab + 1));
    u32 slot = map->findSlot(keyPtr);
    if (slot != map->capacity()) {
        Word const* v = map->slotVal(slot);
        for (u32 i = 0; i < vS; ++i) vm.reg((u16)(dst + i)) = v[i];
    } else {
        // Default value sits at args (ab + 1 + kS .. ab + 1 + kS + vS - 1).
        Word const* dflt = &vm.reg((u16)(ab + 1 + kS));
        for (u32 i = 0; i < vS; ++i) vm.reg((u16)(dst + i)) = dflt[i];
    }
}

// getOrElse: [K:V], K, (K) -> V  ->  V
// Returns the mapped value if the key is present; otherwise calls the fallback
// with the key and returns its result. The fallback runs only on a miss (lazy),
// unlike getOrDefault which always evaluates its default argument.
static void builtin_get_or_else_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(map->type_);
    u32 kS = map->keyStride_;
    u32 vS = map->valueStride_;
    Word const* keyPtr = &vm.reg((u16)(ab + 1));
    u32 slot = map->findSlot(keyPtr);
    if (slot != map->capacity()) {
        Word const* v = map->slotVal(slot);
        for (u32 i = 0; i < vS; ++i) vm.reg((u16)(dst + i)) = v[i];
        return;
    }
    // Miss: invoke the fallback lambda with the key. The result lands native
    // (multi-word) at sb, mirroring fold's accumulator handling.
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1 + kS)).o);
    u16 sb = vm.currentCodeBlock()->numRegs;
    placeLambdaArgSlot(vm, sb, keyPtr, mt->keyType_);
    callOneArg(vm, fn, sb);
    for (u32 i = 0; i < vS; ++i) vm.reg((u16)(dst + i)) = vm.reg((u16)(sb + i));
}

// put: [K:V], K, V -> [K:V]
static void builtin_put_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(map->type_);
    u32 kS = map->keyStride_;
    auto* result = new MapObj(mt);
    result->copyFrom(*map);
    Word const* key = &vm.reg((u16)(ab + 1));
    Word const* val = &vm.reg((u16)(ab + 1 + kS));
    result->insertOrUpdate(key, val);
    vm.reg(dst).o = result;
}

// put!: [K:V], K, V -> [K:V]  -- mutating; returns the same map for chaining
static void builtin_put_bang_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    u32 kS = map->keyStride_;
    Word const* key = &vm.reg((u16)(ab + 1));
    Word const* val = &vm.reg((u16)(ab + 1 + kS));
    map->insertOrUpdate(key, val);
    vm.reg(dst).o = map;
}

// remove: [K:V], K -> [K:V]
static void builtin_remove_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(map->type_);
    auto* result = new MapObj(mt);
    result->copyFrom(*map);
    Word const* key = &vm.reg((u16)(ab + 1));
    result->eraseEntry(key);
    vm.reg(dst).o = result;
}

// remove!: [K:V], K -> [K:V]  -- mutating; returns the same map for chaining
static void builtin_remove_bang_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    Word const* key = &vm.reg((u16)(ab + 1));
    map->eraseEntry(key);
    vm.reg(dst).o = map;
}

// clear!: [K:V] -> [K:V]  -- mutating; removes every entry, returns the same map
static void builtin_clear_bang_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    map->clear();
    vm.reg(dst).o = map;
}

// contains: [K:V], K -> Bool
static void builtin_contains_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    Word const* keyPtr = &vm.reg((u16)(ab + 1));
    vm.reg(dst).i = (map->findSlot(keyPtr) != map->capacity()) ? 1 : 0;
}

// keys: [K:V] -> [K]
// Phase 4g.11: Map stores inline-composite keys natively, so we copy them
// directly into the array backend.
static void builtin_keys_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(map->type_);
    Type* kt = mt->keyType_;
    auto* arrType = vm.arrayType(kt);
    u32 cap = map->capacity();
    switch (arrayBackendFor(kt)) {
        case ArrayBackend::Complex: {
            auto* arr = new PodArray<x64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                Word const* k = map->slotKey(i);
                arr->v.push_back(x64(k[0].f, k[1].f));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Fraction: {
            auto* arr = new PodArray<r64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                Word const* k = map->slotKey(i);
                arr->v.push_back(r64(k[0].i, k[1].i));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Float: {
            auto* arr = new PodArray<f64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                arr->v.push_back(map->slotKey(i)[0].f);
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Int: {
            auto* arr = new PodArray<i64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                arr->v.push_back(map->slotKey(i)[0].i);
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Inline: {
            auto* arr = new InlineArray(arrType);
            arr->reserve(map->size());
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                arr->pushSlot(map->slotKey(i));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Obj: {
            auto* arr = new ObjArray(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                arr->push(map->slotKey(i)[0].o);
            }
            vm.reg(dst).o = arr;
            return;
        }
    }
}

// values: [K:V] -> [V]
static void builtin_values_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(map->type_);
    Type* vt = mt->valueType_;
    auto* arrType = vm.arrayType(vt);
    u32 cap = map->capacity();
    switch (arrayBackendFor(vt)) {
        case ArrayBackend::Complex: {
            auto* arr = new PodArray<x64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                Word const* v = map->slotVal(i);
                arr->v.push_back(x64(v[0].f, v[1].f));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Fraction: {
            auto* arr = new PodArray<r64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                Word const* v = map->slotVal(i);
                arr->v.push_back(r64(v[0].i, v[1].i));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Float: {
            auto* arr = new PodArray<f64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                arr->v.push_back(map->slotVal(i)[0].f);
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Int: {
            auto* arr = new PodArray<i64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                arr->v.push_back(map->slotVal(i)[0].i);
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Inline: {
            auto* arr = new InlineArray(arrType);
            arr->reserve(map->size());
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                arr->pushSlot(map->slotVal(i));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Obj: {
            auto* arr = new ObjArray(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (map->slotState(i) != MapObj::SlotOccupied) continue;
                arr->push(map->slotVal(i)[0].o);
            }
            vm.reg(dst).o = arr;
            return;
        }
    }
}

// merge: [K:V], [K:V] -> [K:V]
static void builtin_merge_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<MapObj*>(vm.reg(ab).o);
    auto* b = static_cast<MapObj*>(vm.reg(ab + 1).o);
    auto* mt = static_cast<MapType*>(a->type_);
    auto* result = new MapObj(mt);
    result->copyFrom(*a);
    Type* kt = mt->keyType_;
    Type* vt = mt->valueType_;
    u32 bCap = b->capacity();
    for (u32 i = 0; i < bCap; ++i) {
        if (b->slotState(i) != MapObj::SlotOccupied) continue;
        Word const* k = b->slotKey(i);
        Word const* v = b->slotVal(i);
        result->insertOrUpdate(k, v);
    }
    vm.reg(dst).o = result;
}

// mergeIfAbsent: [K:V], [K:V] -> [K:V]  -- add b's entries to a copy of a only
// for keys not already in a; existing keys keep a's values.
static void builtin_merge_if_absent_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<MapObj*>(vm.reg(ab).o);
    auto* b = static_cast<MapObj*>(vm.reg(ab + 1).o);
    auto* mt = static_cast<MapType*>(a->type_);
    auto* result = new MapObj(mt);
    result->copyFrom(*a);
    u32 bCap = b->capacity();
    for (u32 i = 0; i < bCap; ++i) {
        if (b->slotState(i) != MapObj::SlotOccupied) continue;
        Word const* k = b->slotKey(i);
        if (result->findSlot(k) != result->capacity()) continue;
        result->insertOrUpdate(k, b->slotVal(i));
    }
    vm.reg(dst).o = result;
}

// mergeIfPresent: [K:V], [K:V] -> [K:V]  -- overwrite values in a copy of a only
// for keys that already exist in a; keys unique to b are ignored.
static void builtin_merge_if_present_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<MapObj*>(vm.reg(ab).o);
    auto* b = static_cast<MapObj*>(vm.reg(ab + 1).o);
    auto* mt = static_cast<MapType*>(a->type_);
    auto* result = new MapObj(mt);
    result->copyFrom(*a);
    u32 bCap = b->capacity();
    for (u32 i = 0; i < bCap; ++i) {
        if (b->slotState(i) != MapObj::SlotOccupied) continue;
        Word const* k = b->slotKey(i);
        if (result->findSlot(k) == result->capacity()) continue;
        result->insertOrUpdate(k, b->slotVal(i));
    }
    vm.reg(dst).o = result;
}

// Forward declarations for set builtins used in shared resolvers
static void builtin_remove_set(VM& vm, u16 dst, u16, u16 ab);
static void builtin_remove_bang_set(VM& vm, u16 dst, u16, u16 ab);
static void builtin_contains_set(VM& vm, u16 dst, u16, u16 ab);

// Map resolvers
static bool resolve_get_map(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() == 2) {
        if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
            if (args[1] != pm->keyType_) return false;
            pt = {pm, pm->keyType_}; rt = compiler.optionType(pm->valueType_); cf = builtin_get_pmap; return true;
        }
        auto* mt = dynamic_cast<MapType*>(args[0]);
        if (!mt) return false;
        if (args[1] != mt->keyType_) return false;
        pt = {mt, mt->keyType_}; rt = compiler.optionType(mt->valueType_); cf = builtin_get_map; return true;
    }
    if (args.size() == 3) {
        if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
            if (args[1] != pm->keyType_ || args[2] != pm->valueType_) return false;
            pt = {pm, pm->keyType_, pm->valueType_}; rt = pm->valueType_; cf = builtin_get_pmap_default; return true;
        }
        auto* mt = dynamic_cast<MapType*>(args[0]);
        if (!mt) return false;
        if (args[1] != mt->keyType_) return false;
        if (args[2] != mt->valueType_) return false;
        pt = {mt, mt->keyType_, mt->valueType_}; rt = mt->valueType_; cf = builtin_get_map_default; return true;
    }
    return false;
}

// getOrDefault: [K:V], K, V -> V  -- eager default; same behavior as get/3.
static bool resolve_get_or_default(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 3) return false;
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    if (args[1] != mt->keyType_ || args[2] != mt->valueType_) return false;
    pt = {mt, mt->keyType_, mt->valueType_}; rt = mt->valueType_;
    cf = builtin_get_map_default; return true;
}

// getOrElse: [K:V], K, (K) -> V  ->  V  -- lazy fallback computed from the key.
static bool resolve_get_or_else(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 3) return false;
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    if (args[1] != mt->keyType_) return false;
    auto* ft = dynamic_cast<FunctionType*>(args[2]);
    if (!ft) return false;
    if (ft->argTypes_.size() != 1 || ft->argTypes_[0] != mt->keyType_) return false;
    if (ft->returnType_ != mt->valueType_) return false;
    pt = {mt, mt->keyType_, ft}; rt = mt->valueType_;
    cf = builtin_get_or_else_map; return true;
}

static bool resolve_put(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 3) return false;
    if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
        if (args[1] != pm->keyType_ || args[2] != pm->valueType_) return false;
        pt = {pm, pm->keyType_, pm->valueType_}; rt = pm; cf = builtin_put_pmap; return true;
    }
    if (auto* pv = dynamic_cast<PersistentVectorType*>(args[0])) {
        // put: #[T], Int, T -> #[T]  (returns a new vector with element i replaced)
        if (args[1] != compiler.intType() || args[2] != pv->elemType_) return false;
        pt = {pv, compiler.intType(), pv->elemType_}; rt = pv; cf = builtin_put_at_pvec; return true;
    }
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    if (args[1] != mt->keyType_ || args[2] != mt->valueType_) return false;
    pt = {mt, mt->keyType_, mt->valueType_}; rt = mt; cf = builtin_put_map; return true;
}

static bool resolve_put_bang(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 3) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        // put!: [T], Int, T -> [T]  -- same semantics as a[i] = v (cyclic
        // index); returns the same array for chaining
        if (args[1] != compiler.intType() || args[2] != at->elemType_) return false;
        pt = {at, compiler.intType(), at->elemType_}; rt = at; cf = builtin_put_bang_array; return true;
    }
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    if (args[1] != mt->keyType_ || args[2] != mt->valueType_) return false;
    pt = {mt, mt->keyType_, mt->valueType_}; rt = mt; cf = builtin_put_bang_map; return true;
}

static bool resolve_at(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at) return false;
    // at: [T], [Int] -> [T]  -- gather form, mirroring a[[i1,i2,...]]
    if (auto* idxAt = dynamic_cast<ArrayType*>(args[1])) {
        if (idxAt->elemType_ != compiler.intType()) return false;
        pt = {at, idxAt}; rt = at; cf = builtin_at_multi_array; return true;
    }
    // at: [T], Int -> T  -- same semantics as a[i] (cyclic index)
    if (args[1] != compiler.intType()) return false;
    pt = {at, compiler.intType()}; rt = at->elemType_; cf = builtin_at_array; return true;
}

static bool resolve_remove(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
        if (args[1] != pm->keyType_) return false;
        pt = {pm, pm->keyType_}; rt = pm; cf = builtin_remove_pmap; return true;
    }
    if (auto* mt = dynamic_cast<MapType*>(args[0])) {
        if (args[1] != mt->keyType_) return false;
        pt = {mt, mt->keyType_}; rt = mt; cf = builtin_remove_map; return true;
    }
    if (auto* st = dynamic_cast<SetType*>(args[0])) {
        if (args[1] != st->elemType_) return false;
        pt = {st, st->elemType_}; rt = st; cf = builtin_remove_set; return true;
    }
    return false;
}

static bool resolve_remove_bang(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 2) return false;
    if (auto* mt = dynamic_cast<MapType*>(args[0])) {
        if (args[1] != mt->keyType_) return false;
        pt = {mt, mt->keyType_}; rt = mt; cf = builtin_remove_bang_map; return true;
    }
    if (auto* st = dynamic_cast<SetType*>(args[0])) {
        if (args[1] != st->elemType_) return false;
        pt = {st, st->elemType_}; rt = st; cf = builtin_remove_bang_set; return true;
    }
    return false;
}

static bool resolve_contains(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
        if (args[1] != pm->keyType_) return false;
        pt = {pm, pm->keyType_}; rt = compiler.boolType(); cf = builtin_contains_pmap; return true;
    }
    if (auto* mt = dynamic_cast<MapType*>(args[0])) {
        if (args[1] != mt->keyType_) return false;
        pt = {mt, mt->keyType_}; rt = compiler.boolType(); cf = builtin_contains_map; return true;
    }
    if (auto* st = dynamic_cast<SetType*>(args[0])) {
        if (args[1] != st->elemType_) return false;
        pt = {st, st->elemType_}; rt = compiler.boolType(); cf = builtin_contains_set; return true;
    }
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        if (args[1] != at->elemType_) return false;
        pt = {at, at->elemType_}; rt = compiler.boolType(); cf = builtin_contains_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        if (args[1] != lt->elemType_) return false;
        pt = {lt, lt->elemType_}; rt = compiler.boolType(); cf = builtin_contains_list; return true;
    }
    return false;
}

static bool resolve_keys(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
        pt = {pm}; rt = compiler.persistentVectorType(pm->keyType_); cf = builtin_keys_pmap; return true;
    }
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    pt = {mt}; rt = compiler.arrayType(mt->keyType_); cf = builtin_keys_map; return true;
}

static bool resolve_values(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
        pt = {pm}; rt = compiler.persistentVectorType(pm->valueType_); cf = builtin_values_pmap; return true;
    }
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    pt = {mt}; rt = compiler.arrayType(mt->valueType_); cf = builtin_values_map; return true;
}

static bool resolve_merge(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
        if (args[1] != pm) return false;
        pt = {pm, pm}; rt = pm; cf = builtin_merge_pmap; return true;
    }
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    if (args[1] != mt) return false;
    pt = {mt, mt}; rt = mt; cf = builtin_merge_map; return true;
}

static bool resolve_merge_if_absent(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 2) return false;
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    if (args[1] != mt) return false;
    pt = {mt, mt}; rt = mt; cf = builtin_merge_if_absent_map; return true;
}

static bool resolve_merge_if_present(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 2) return false;
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    if (args[1] != mt) return false;
    pt = {mt, mt}; rt = mt; cf = builtin_merge_if_present_map; return true;
}

// pairs: [K:V] -> Array[(K, V)]
//
// Phase 4g.23: dispatch on the result tuple's array backend so that
// Inline-repr tuples (small enough to fit in <= 4 words) land in an
// InlineArray with native stride storage. The previous always-ObjArray
// implementation produced an array whose `length` / index / `@` paths
// were misinterpreted by callers that asked arrayBackendFor(tt) and got
// `Inline` -- arrayLen would static_cast to InlineArray and divide
// numTuples by stride, returning 0.
static void builtin_pairs_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(map->type_);
    auto alloc = rt::STLAllocator<Type*>{&vm.allocator()};
    Vec<Type*> fields{alloc};
    fields.push_back(mt->keyType_);
    fields.push_back(mt->valueType_);
    auto* tt = vm.tupleType(fields);
    auto* resAT = vm.arrayType(tt);
    Type* kt = mt->keyType_;
    Type* vt = mt->valueType_;
    u32 cap = map->capacity();
    auto const& kf = tt->layout_[0];
    auto const& vf = tt->layout_[1];

    if (arrayBackendFor(tt) == ArrayBackend::Inline) {
        auto* arr = new InlineArray(resAT);
        arr->reserve(map->size());
        u32 stride = tt->sizeWords_;
        Vec<Word> scratch(stride, Word{}, rt::STLAllocator<Word>{&vm.allocator()});
        for (u32 i = 0; i < cap; ++i) {
            if (map->slotState(i) != MapObj::SlotOccupied) continue;
            Word const* k = map->slotKey(i);
            Word const* v = map->slotVal(i);
            for (u8 j = 0; j < kf.sizeWords; ++j) scratch[kf.wordOffset + j] = k[j];
            for (u8 j = 0; j < vf.sizeWords; ++j) scratch[vf.wordOffset + j] = v[j];
            arr->pushSlot(scratch.data());
        }
        vm.reg(dst).o = arr;
        return;
    }

    auto* result = new ObjArray(resAT);
    for (u32 i = 0; i < cap; ++i) {
        if (map->slotState(i) != MapObj::SlotOccupied) continue;
        auto* tup = Tuple::create(tt, 2);
        Word const* k = map->slotKey(i);
        Word const* v = map->slotVal(i);
        // Phase 4g.13: tuple stores fields natively per layout. Copy words
        // directly from Map slots (which are already native) and use
        // payloadRetain for ARC across both 1-word and multi-word shapes.
        for (u8 j = 0; j < kf.sizeWords; ++j) tup->v[kf.wordOffset + j] = k[j];
        for (u8 j = 0; j < vf.sizeWords; ++j) tup->v[vf.wordOffset + j] = v[j];
        result->push(tup);
    }
    vm.reg(dst).o = result;
}

static bool resolve_pairs(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    auto alloc = rt::STLAllocator<Type*>{nullptr};
    Vec<Type*> fields{alloc};
    fields.push_back(mt->keyType_);
    fields.push_back(mt->valueType_);
    auto* tt = compiler.tupleType(fields);
    pt = {mt}; rt = compiler.arrayType(tt); cf = builtin_pairs_map; return true;
}

// ============================================================================
// Option builtins
// ============================================================================

static bool isOptionType(Type* t) {
    auto* et = dynamic_cast<EnumType*>(t);
    if (!et) return false;
    auto s = et->name_->str();
    return s.substr(0, 7) == "Option<";
}

// panic: String -> Void. Print the message and halt execution -- the
// user-facing counterpart of unwrap-on-none's trap, for library code that
// must not continue past a failure (e.g. a synthdef that failed to
// compile). The message goes to the VM's print output so it lands next to
// the output of the code that panicked.
static void builtin_panic(VM& vm, u16, u16, u16 ab) {
    auto* s = static_cast<StringObj*>(vm.reg(ab).o);
    fprintf(vm.printOutput(), "Error: %.*s\n", (int)s->s.size(), s->s.data());
    // TZPL_PANIC_STACK=1: the call stack that led here, to stderr (a panic
    // in library code names the failure, not where it was reached from).
    if (std::getenv("TZPL_PANIC_STACK")) { vm.dumpCallStack(); }
    vm.haltWithError();
}

// unwrap: Option<T> -> T
//
// Phase 4g.15: heap Enum payload stored natively in v[]. Copy the case's
// payload words into the multi-word dst slot.
static void builtin_unwrap(VM& vm, u16 dst, u16, u16 ab) {
    auto* e = static_cast<Enum*>(vm.reg(ab).o);
    if (e->which_ != 0) {
        fprintf(vm.printOutput(), "Error: unwrap called on none\n");
        vm.haltWithError();
        return;
    }
    auto* et = static_cast<EnumType*>(e->type_);
    Type* ct = et->cases_[0].type;
    u32 sw = (ct && ct->sizeWords_ > 0) ? ct->sizeWords_ : 1;
    for (u32 i = 0; i < sw; ++i) vm.reg((u16)(dst + i)) = e->v[i];
}

// Phase 3 NullablePtrEnum variant: Option<T> stored as nullable Obj*.
// On null (None), halts; otherwise returns the pointer as the inner value.
static void builtin_unwrap_nullableptr(VM& vm, u16 dst, u16, u16 ab) {
    if (!vm.reg(ab).o) {
        fprintf(vm.printOutput(), "Error: unwrap called on none\n");
        vm.haltWithError();
        return;
    }
    vm.reg(dst).o = vm.reg(ab).o;
}

// unwrapOr: Option<T>, T -> T
static void builtin_unwrapOr(VM& vm, u16 dst, u16, u16 ab) {
    auto* e = static_cast<Enum*>(vm.reg(ab).o);
    auto* et = static_cast<EnumType*>(e->type_);
    Type* ct = et->cases_[0].type;
    u32 sw = (ct && ct->sizeWords_ > 0) ? ct->sizeWords_ : 1;
    if (e->which_ == 0) {
        // Phase 4g.15: native multi-word payload copy from heap Enum's v[].
        for (u32 i = 0; i < sw; ++i) vm.reg((u16)(dst + i)) = e->v[i];
    } else {
        u16 fallback = (u16)(ab + 1);
        for (u32 i = 0; i < sw; ++i) vm.reg((u16)(dst + i)) = vm.reg((u16)(fallback + i));
    }
}

// Phase 3 NullablePtrEnum variant.
static void builtin_unwrapOr_nullableptr(VM& vm, u16 dst, u16, u16 ab) {
    if (vm.reg(ab).o) {
        vm.reg(dst).o = vm.reg(ab).o;
    } else {
        vm.reg(dst) = vm.reg(ab + 1);
    }
}

// isSome: Option<T> -> Bool
static void builtin_isSome(VM& vm, u16 dst, u16, u16 ab) {
    auto* e = static_cast<Enum*>(vm.reg(ab).o);
    vm.reg(dst).i = (e->which_ == 0) ? 1 : 0;
}

// Phase 3 NullablePtrEnum variant: non-null pointer means Some.
static void builtin_isSome_nullableptr(VM& vm, u16 dst, u16, u16 ab) {
    vm.reg(dst).i = vm.reg(ab).o ? 1 : 0;
}

// isNone: Option<T> -> Bool
static void builtin_isNone(VM& vm, u16 dst, u16, u16 ab) {
    auto* e = static_cast<Enum*>(vm.reg(ab).o);
    vm.reg(dst).i = (e->which_ == 1) ? 1 : 0;
}

// Phase 3 NullablePtrEnum variant.
static void builtin_isNone_nullableptr(VM& vm, u16 dst, u16, u16 ab) {
    vm.reg(dst).i = vm.reg(ab).o ? 0 : 1;
}

// Phase 4g.6: Inline Option variants -- arg arrives as a multi-word slot
// [discriminant, payload...]. Read the discriminant from word 0 without
// going through a heap Enum*. The payload starts at word 1 (layout_[which]
// .wordOffset = 1 for non-Void cases per classifyImpl). For non-void
// payloads we copy `payloadSizeWords` consecutive words into dst.
static void builtin_unwrap_inline(VM& vm, u16 dst, u16, u16 ab) {
    if (vm.reg(ab).i != 0) {
        fprintf(vm.printOutput(), "Error: unwrap called on none\n");
        vm.haltWithError();
        return;
    }
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* primTT = static_cast<TupleType*>(prim->type_);
    auto* et = static_cast<EnumType*>(primTT->fields_[0]);
    u32 n = (u32)et->layout_[0].sizeWords;
    for (u32 i = 0; i < n; ++i) vm.reg((u16)(dst + i)) = vm.reg((u16)(ab + 1 + i));
}

static void builtin_unwrapOr_inline(VM& vm, u16 dst, u16, u16 ab) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* primTT = static_cast<TupleType*>(prim->type_);
    auto* et = static_cast<EnumType*>(primTT->fields_[0]);
    u32 n = (u32)et->layout_[0].sizeWords;
    if (vm.reg(ab).i == 0) {
        for (u32 i = 0; i < n; ++i) vm.reg((u16)(dst + i)) = vm.reg((u16)(ab + 1 + i));
    } else {
        u16 fallback = (u16)(ab + et->sizeWords_);
        for (u32 i = 0; i < n; ++i) vm.reg((u16)(dst + i)) = vm.reg((u16)(fallback + i));
    }
}

static void builtin_isSome_inline(VM& vm, u16 dst, u16, u16 ab) {
    vm.reg(dst).i = (vm.reg(ab).i == 0) ? 1 : 0;
}

static void builtin_isNone_inline(VM& vm, u16 dst, u16, u16 ab) {
    vm.reg(dst).i = (vm.reg(ab).i == 1) ? 1 : 0;
}

// Option resolvers. Phase 4g.6: route Inline Option through the inline-
// arg variants (read discriminant/payload directly from multi-word slots).
static bool resolve_unwrap(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* et = dynamic_cast<EnumType*>(args[0]);
    if (!et || !isOptionType(et)) return false;
    pt = {et}; rt = et->cases_[0].type;
    if (et->repr_ == Type::Repr::NullablePtrEnum) cf = builtin_unwrap_nullableptr;
    else if (et->repr_ == Type::Repr::Inline)     cf = builtin_unwrap_inline;
    else                                          cf = builtin_unwrap;
    return true;
}

static bool resolve_unwrapOr(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* et = dynamic_cast<EnumType*>(args[0]);
    if (!et || !isOptionType(et)) return false;
    Type* innerType = et->cases_[0].type;
    if (args[1] != innerType) return false;
    pt = {et, innerType}; rt = innerType;
    if (et->repr_ == Type::Repr::NullablePtrEnum) cf = builtin_unwrapOr_nullableptr;
    else if (et->repr_ == Type::Repr::Inline)     cf = builtin_unwrapOr_inline;
    else                                          cf = builtin_unwrapOr;
    return true;
}

static bool resolve_isSome(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* et = dynamic_cast<EnumType*>(args[0]);
    if (!et || !isOptionType(et)) return false;
    pt = {et}; rt = compiler.boolType();
    if (et->repr_ == Type::Repr::NullablePtrEnum) cf = builtin_isSome_nullableptr;
    else if (et->repr_ == Type::Repr::Inline)     cf = builtin_isSome_inline;
    else                                          cf = builtin_isSome;
    return true;
}

static bool resolve_isNone(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* et = dynamic_cast<EnumType*>(args[0]);
    if (!et || !isOptionType(et)) return false;
    pt = {et}; rt = compiler.boolType();
    if (et->repr_ == Type::Repr::NullablePtrEnum) cf = builtin_isNone_nullableptr;
    else if (et->repr_ == Type::Repr::Inline)     cf = builtin_isNone_inline;
    else                                          cf = builtin_isNone;
    return true;
}

// ============================================================================
// Ref builtins: ref, deref, setref
// ============================================================================

// ref(T) -> Ref<T>  -- per-type CFuns for value types

static void builtin_ref_int(VM& vm, u16 dst, u16, u16 ab) {
    auto* ref = new RefValue(vm.refType(vm.intType()));
    ref->value_ = vm.reg(ab);
    vm.reg(dst).o = ref;
}

static void builtin_ref_float(VM& vm, u16 dst, u16, u16 ab) {
    auto* ref = new RefValue(vm.refType(vm.floatType()));
    ref->value_ = vm.reg(ab);
    vm.reg(dst).o = ref;
}

static void builtin_ref_bool(VM& vm, u16 dst, u16, u16 ab) {
    auto* ref = new RefValue(vm.refType(vm.boolType()));
    ref->value_ = vm.reg(ab);
    vm.reg(dst).o = ref;
}

static void builtin_ref_symbol(VM& vm, u16 dst, u16, u16 ab) {
    auto* ref = new RefValue(vm.refType(vm.symbolType()));
    ref->value_ = vm.reg(ab);
    vm.reg(dst).o = ref;
}

// ref for object types
static void builtin_ref_obj(VM& vm, u16 dst, u16, u16 ab) {
    auto* ref = new RefValue(vm.refType(vm.reg(ab).o->type_));
    ref->value_ = vm.reg(ab);
    vm.reg(dst).o = ref;
}

// ref(InlineComposite) -> InlineRef
// Phase 4g.6: ref(InlineComposite) now reads its arg as a multi-word slot
// directly (no boxing). The elem type is recovered from the resolved
// Primitive's TupleType so we can size the InlineRef and walk pointers.
static void builtin_ref_inline(VM& vm, u16 dst, u16, u16 ab) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* primTT = static_cast<TupleType*>(prim->type_);
    Type* et = primTT->fields_[0];
    auto* refType = static_cast<RefType*>(vm.refType(et));
    auto* ref = InlineRef::create(refType);
    u32 n = ref->sizeWords_;
    for (u32 i = 0; i < n; ++i) ref->v[i] = vm.reg((u16)(ab + i));
    // Retain embedded Obj* fields in the new payload (the caller's regs are
    // about to be reclaimed). Mirrors op_make_ref_inline's ARC walk.
    vm.reg(dst).o = ref;
}

// deref(Ref<T>) -> T. Phase 4g.6: for InlineRef, copy the inline payload
// directly into the multi-word dst slot -- no temp boxed Tuple/Struct/Enum.
// Phase 4g.23: Complex/Fraction are 2-word native at builtin boundaries, so
// they use InlineRef too.
static void builtin_deref(VM& vm, u16 dst, u16, u16 ab) {
    auto* obj = vm.reg(ab).o;
    auto* refType = static_cast<RefType*>(obj->type_);
    Type* et = refType->elemType_;
    if (et && et->repr_ == Type::Repr::Inline && et->sizeWords_ > 1) {
        auto* ref = static_cast<InlineRef*>(obj);
        u32 n = ref->sizeWords_;
        for (u32 i = 0; i < n; ++i) vm.reg((u16)(dst + i)) = ref->v[i];
        return;
    }
    auto* ref = static_cast<RefValue*>(obj);
    vm.reg(dst) = ref->value_;
}

// setref(T, Ref<T>) -> T. Phase 4g.6: for InlineRef, mutate the payload
// in place from the multi-word arg slot -- no temp box, no unboxInto.
static void builtin_setref(VM& vm, u16 dst, u16, u16 ab) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* primTT = static_cast<TupleType*>(prim->type_);
    Type* et = primTT->fields_[0];
    // Phase 4g.23: Complex/Fraction (Inline, 2 words) also route through
    // InlineRef -- they are 2-word native at builtin boundaries since 4f.
    bool inlineComposite = et && et->repr_ == Type::Repr::Inline
        && et->sizeWords_ > 1;
    if (inlineComposite) {
        u32 n = (u32)et->sizeWords_;
        // Ref is the 2nd arg; it lives at ab + n (sizeWords of inline T).
        u16 refReg = (u16)(ab + n);
        auto* ref = static_cast<InlineRef*>(vm.reg(refReg).o);
        for (u32 i = 0; i < n; ++i) ref->v[i] = vm.reg((u16)(ab + i));
        // Result is the assigned value; copy back out if dst != ab.
        if (dst != ab) {
            for (u32 i = 0; i < n; ++i) vm.reg((u16)(dst + i)) = vm.reg((u16)(ab + i));
        }
        return;
    }
    auto* ref = static_cast<RefValue*>(vm.reg(ab + 1).o);
    auto* refType = static_cast<RefType*>(ref->type_);
    Word newVal = vm.reg(ab);
    if (storesObjPtr(refType->elemType_)) {
    }
    ref->value_ = newVal;
    vm.reg(dst) = newVal;
}

// --- Ref template resolvers ---

static bool resolve_ref(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    Type* t = args[0];
    // Phase 4g.23: Complex/Fraction (Inline, 2 words) also route through
    // builtin_ref_inline since their values are 2-word native at the call
    // boundary; the previous resolve_ref path sent them to builtin_ref_obj
    // and tried to read a 1-Word Obj* that doesn't exist.
    bool inlineComposite = t && t->repr_ == Type::Repr::Inline
        && t->sizeWords_ > 1;
    if (t == compiler.intType())         cf = builtin_ref_int;
    else if (t == compiler.floatType())  cf = builtin_ref_float;
    else if (t == compiler.boolType())   cf = builtin_ref_bool;
    else if (t == compiler.symbolType()) cf = builtin_ref_symbol;
    else if (t && t->repr_ == Type::Repr::DiscriminantEnum) cf = builtin_ref_int;
    else if (inlineComposite)            cf = builtin_ref_inline;
    else if (t->isObjType())             cf = builtin_ref_obj;
    else return false;
    pt = {t};
    rt = compiler.refType(t);
    return true;
}

static bool resolve_deref(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* rft = dynamic_cast<RefType*>(args[0]);
    if (!rft) return false;
    pt = {rft};
    rt = rft->elemType_;
    cf = builtin_deref;
    return true;
}

static int numericRank(Compiler& c, Type* t) {
    if (t == c.boolType()) return 0;
    if (t == c.intType()) return 1;
    if (t == c.fractionType()) return 2;
    if (t == c.floatType()) return 3;
    if (t == c.complexType()) return 4;
    return -1;
}

static bool isNumericPromotion(Compiler& c, Type* from, Type* to) {
    int fromRank = numericRank(c, from);
    int toRank = numericRank(c, to);
    return fromRank >= 0 && toRank >= 0 && fromRank <= toRank;
}

// setref(T, Ref<T>) -> T
static bool resolve_setref(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* rft = dynamic_cast<RefType*>(args[1]);
    if (!rft) return false;
    if (args[0] != rft->elemType_ && !isNumericPromotion(compiler, args[0], rft->elemType_))
        return false;
    pt = {rft->elemType_, rft};
    rt = rft->elemType_;
    cf = builtin_setref;
    return true;
}

// setref(Ref<T>, T) -> T. Phase 4g.6: same migration as builtin_setref but
// with the Ref first and the new value second.
static void builtin_setref_rev(VM& vm, u16 dst, u16, u16 ab) {
    auto* obj = vm.reg(ab).o;
    auto* refType = static_cast<RefType*>(obj->type_);
    Type* et = refType->elemType_;
    if (et && et->repr_ == Type::Repr::Inline && et->sizeWords_ > 1) {
        auto* ref = static_cast<InlineRef*>(obj);
        // The new value is the 2nd arg; lives at ab + 1 (Ref is 1 word).
        u32 n = (u32)et->sizeWords_;
        u16 valReg = (u16)(ab + 1);
        for (u32 i = 0; i < n; ++i) ref->v[i] = vm.reg((u16)(valReg + i));
        if (dst != valReg) {
            for (u32 i = 0; i < n; ++i) vm.reg((u16)(dst + i)) = vm.reg((u16)(valReg + i));
        }
        return;
    }
    auto* ref = static_cast<RefValue*>(obj);
    Word newVal = vm.reg(ab + 1);
    if (storesObjPtr(refType->elemType_)) {
    }
    ref->value_ = newVal;
    vm.reg(dst) = newVal;
}

static bool resolve_setref_rev(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* rft = dynamic_cast<RefType*>(args[0]);
    if (!rft) return false;
    if (args[1] != rft->elemType_ && !isNumericPromotion(compiler, args[1], rft->elemType_))
        return false;
    pt = {rft, rft->elemType_};
    rt = rft->elemType_;
    cf = builtin_setref_rev;
    return true;
}

// next: Coroutine<T> -> Option<T>
static bool resolve_next(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* ct = dynamic_cast<CoroutineType*>(args[0]);
    if (!ct) return false;
    pt = {ct};
    rt = compiler.optionType(ct->yieldType_);
    cf = nullptr;  // codegen handles this specially via op_coro_resume
    return true;
}

// await: Future<T> -> T  (codegen lowers to op_future_await / op_future_block)
static bool resolve_await(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* ft = dynamic_cast<FutureType*>(args[0]);
    if (!ft) return false;
    pt = {ft};
    rt = ft->valueType_;
    cf = nullptr;  // codegen handles this specially (await is not a normal call)
    return true;
}

// ready: T -> Future<T>  (an already-resolved future; codegen: op_future_ready)
static bool resolve_ready(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    pt = {args[0]};
    rt = compiler.futureType(args[0]);
    cf = nullptr;  // codegen handles this specially
    return true;
}

// delay: Float -> Future<Void>  (codegen: op_delay; schedules a virtual-beat
// timer on the VM async loop). Accepts any numeric scalar; coerced to Float.
static bool resolve_delay(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    Type* a = args[0];
    if (a != compiler.intType() && a != compiler.floatType()) return false;
    pt = {compiler.floatType()};
    rt = compiler.futureType(compiler.voidType());
    cf = nullptr;  // codegen handles this specially via op_delay
    return true;
}

// yield: T -> Void
static bool resolve_yield(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    pt = {args[0]};
    rt = compiler.voidType();
    cf = nullptr;  // codegen handles this specially via op_yield
    return true;
}

// yieldAll: Coroutine<T> -> Void
static bool resolve_yieldAll(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* ct = dynamic_cast<CoroutineType*>(args[0]);
    if (!ct) return false;
    pt = {ct};
    rt = compiler.voidType();
    cf = nullptr;  // codegen handles this specially
    return true;
}

// ============================================================================
// Set builtins
// ============================================================================

// length: Set<T> -> Int
static void builtin_length_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* set = static_cast<SetObj*>(vm.reg(ab).o);
    vm.reg(dst).i = (i64)set->size();
}

// isEmpty: Set<T> -> Bool
static void builtin_isEmpty_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* set = static_cast<SetObj*>(vm.reg(ab).o);
    vm.reg(dst).i = set->empty() ? 1 : 0;
}

// insert!: Set<T>, T -> Set<T>  -- mutating; returns the same set for chaining
static void builtin_insert_bang_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* set = static_cast<SetObj*>(vm.reg(ab).o);
    Word const* elem = &vm.reg((u16)(ab + 1));
    set->insertElem(elem);
    vm.reg(dst).o = set;
}

// pop!: Set<T> -> T  -- mutating; pops and returns an arbitrary element.
// Pops from the first occupied slot encountered. Caller is responsible for
// ensuring the set is non-empty; on an empty set, dst is left untouched.
static void builtin_pop_bang_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* set = static_cast<SetObj*>(vm.reg(ab).o);
    u32 cap = set->capacity();
    for (u32 i = 0; i < cap; ++i) {
        if (set->slotState(i) != SetObj::SlotOccupied) continue;
        Word const* e = set->slotElem(i);
        u32 stride = set->elemStride_;
        // Copy element words to dst before erasing the slot (eraseElem may
        // release Obj* fields embedded in the slot).
        for (u32 k = 0; k < stride; ++k) vm.reg((u16)(dst + k)) = e[k];
        set->eraseElem(e);
        return;
    }
}

// copy: Set<T> -> Set<T>  -- shallow copy
static void builtin_copy_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* src = static_cast<SetObj*>(vm.reg(ab).o);
    auto* st = static_cast<SetType*>(src->type_);
    auto* result = new SetObj(st);
    result->copyFrom(*src);
    vm.reg(dst).o = result;
}

// copy: Map<K,V> -> Map<K,V>  -- shallow copy
static void builtin_copy_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* src = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(src->type_);
    auto* result = new MapObj(mt);
    result->copyFrom(*src);
    vm.reg(dst).o = result;
}

// add: Set<T>, T -> Set<T>
static void builtin_add_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* src = static_cast<SetObj*>(vm.reg(ab).o);
    auto* st = static_cast<SetType*>(src->type_);
    auto* result = new SetObj(st);
    result->copyFrom(*src);
    Word const* elem = &vm.reg((u16)(ab + 1));
    result->insertElem(elem);
    vm.reg(dst).o = result;
}

// remove: Set<T>, T -> Set<T>
static void builtin_remove_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* src = static_cast<SetObj*>(vm.reg(ab).o);
    auto* st = static_cast<SetType*>(src->type_);
    auto* result = new SetObj(st);
    result->copyFrom(*src);
    Word const* elem = &vm.reg((u16)(ab + 1));
    result->eraseElem(elem);
    vm.reg(dst).o = result;
}

// remove!: Set<T>, T -> Set<T>  -- mutating; returns the same set for chaining
static void builtin_remove_bang_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* set = static_cast<SetObj*>(vm.reg(ab).o);
    Word const* elem = &vm.reg((u16)(ab + 1));
    set->eraseElem(elem);
    vm.reg(dst).o = set;
}

// clear!: Set<T> -> Set<T>  -- mutating; removes every element, returns the same set
static void builtin_clear_bang_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* set = static_cast<SetObj*>(vm.reg(ab).o);
    set->clear();
    vm.reg(dst).o = set;
}

// contains: Set<T>, T -> Bool
static void builtin_contains_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* set = static_cast<SetObj*>(vm.reg(ab).o);
    Word const* elem = &vm.reg((u16)(ab + 1));
    vm.reg(dst).i = (set->findSlot(elem) != set->capacity()) ? 1 : 0;
}

// union: Set<T>, Set<T> -> Set<T>
static void builtin_union_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<SetObj*>(vm.reg(ab).o);
    auto* b = static_cast<SetObj*>(vm.reg(ab + 1).o);
    auto* st = static_cast<SetType*>(a->type_);
    auto* result = new SetObj(st);
    result->copyFrom(*a);
    Type* et = st->elemType_;
    u32 bCap = b->capacity();
    for (u32 i = 0; i < bCap; ++i) {
        if (b->slotState(i) != SetObj::SlotOccupied) continue;
        Word const* e = b->slotElem(i);
        result->insertElem(e);
    }
    vm.reg(dst).o = result;
}

// intersection: Set<T>, Set<T> -> Set<T>
static void builtin_intersection_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<SetObj*>(vm.reg(ab).o);
    auto* b = static_cast<SetObj*>(vm.reg(ab + 1).o);
    auto* st = static_cast<SetType*>(a->type_);
    auto* result = new SetObj(st);
    Type* et = st->elemType_;
    u32 aCap = a->capacity();
    for (u32 i = 0; i < aCap; ++i) {
        if (a->slotState(i) != SetObj::SlotOccupied) continue;
        Word const* e = a->slotElem(i);
        if (b->findSlot(e) == b->capacity()) continue;
        result->insertElem(e);
    }
    vm.reg(dst).o = result;
}

// difference: Set<T>, Set<T> -> Set<T>
static void builtin_difference_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<SetObj*>(vm.reg(ab).o);
    auto* b = static_cast<SetObj*>(vm.reg(ab + 1).o);
    auto* st = static_cast<SetType*>(a->type_);
    auto* result = new SetObj(st);
    Type* et = st->elemType_;
    u32 aCap = a->capacity();
    for (u32 i = 0; i < aCap; ++i) {
        if (a->slotState(i) != SetObj::SlotOccupied) continue;
        Word const* e = a->slotElem(i);
        if (b->findSlot(e) != b->capacity()) continue;
        result->insertElem(e);
    }
    vm.reg(dst).o = result;
}

// toArray: Set<T> -> [T]
// Phase 4g.11: inline-composite elements are stored natively in the set, so
// we copy them directly into the inline array backend.
static void builtin_toArray_set(VM& vm, u16 dst, u16, u16 ab) {
    auto* set = static_cast<SetObj*>(vm.reg(ab).o);
    auto* st = static_cast<SetType*>(set->type_);
    Type* elemType = st->elemType_;
    auto* arrType = vm.arrayType(elemType);
    u32 cap = set->capacity();

    switch (arrayBackendFor(elemType)) {
        case ArrayBackend::Complex: {
            auto* arr = new PodArray<x64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (set->slotState(i) != SetObj::SlotOccupied) continue;
                Word const* e = set->slotElem(i);
                arr->v.push_back(x64(e[0].f, e[1].f));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Fraction: {
            auto* arr = new PodArray<r64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (set->slotState(i) != SetObj::SlotOccupied) continue;
                Word const* e = set->slotElem(i);
                arr->v.push_back(r64(e[0].i, e[1].i));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Float: {
            auto* arr = new PodArray<f64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (set->slotState(i) != SetObj::SlotOccupied) continue;
                arr->v.push_back(set->slotElem(i)[0].f);
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Int: {
            auto* arr = new PodArray<i64>(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (set->slotState(i) != SetObj::SlotOccupied) continue;
                arr->v.push_back(set->slotElem(i)[0].i);
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Inline: {
            auto* arr = new InlineArray(arrType);
            arr->reserve(set->size());
            for (u32 i = 0; i < cap; ++i) {
                if (set->slotState(i) != SetObj::SlotOccupied) continue;
                arr->pushSlot(set->slotElem(i));
            }
            vm.reg(dst).o = arr;
            return;
        }
        case ArrayBackend::Obj: {
            auto* arr = new ObjArray(arrType);
            for (u32 i = 0; i < cap; ++i) {
                if (set->slotState(i) != SetObj::SlotOccupied) continue;
                arr->push(set->slotElem(i)[0].o);
            }
            vm.reg(dst).o = arr;
            return;
        }
    }
}

// Set resolvers
static bool resolve_add_set(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* st = dynamic_cast<SetType*>(args[0]);
    if (!st) return false;
    if (args[1] != st->elemType_) return false;
    pt = {st, st->elemType_}; rt = st; cf = builtin_add_set; return true;
}

static bool resolve_union(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* st = dynamic_cast<SetType*>(args[0]);
    if (!st || args[1] != st) return false;
    pt = {st, st}; rt = st; cf = builtin_union_set; return true;
}

static bool resolve_intersection(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* st = dynamic_cast<SetType*>(args[0]);
    if (!st || args[1] != st) return false;
    pt = {st, st}; rt = st; cf = builtin_intersection_set; return true;
}

static bool resolve_difference(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 2) return false;
    auto* st = dynamic_cast<SetType*>(args[0]);
    if (!st || args[1] != st) return false;
    pt = {st, st}; rt = st; cf = builtin_difference_set; return true;
}

static bool resolve_toArray_set(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* st = dynamic_cast<SetType*>(args[0]);
    if (!st) return false;
    pt = {st}; rt = compiler.arrayType(st->elemType_); cf = builtin_toArray_set; return true;
}

// insert!: Set<T>, T -> Set<T>
static bool resolve_insert_bang_set(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 2) return false;
    auto* st = dynamic_cast<SetType*>(args[0]);
    if (!st || args[1] != st->elemType_) return false;
    pt = {st, st->elemType_}; rt = st; cf = builtin_insert_bang_set; return true;
}

// pop!: Set<T> -> T
static bool resolve_pop_bang_set(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 1) return false;
    auto* st = dynamic_cast<SetType*>(args[0]);
    if (!st) return false;
    pt = {st}; rt = st->elemType_; cf = builtin_pop_bang_set; return true;
}

// copy: Array | Map | Set -> same type (shallow copy)
static bool resolve_copy(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 1) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        pt = {at}; rt = at; cf = builtin_copy_array; return true;
    }
    if (auto* mt = dynamic_cast<MapType*>(args[0])) {
        pt = {mt}; rt = mt; cf = builtin_copy_map; return true;
    }
    if (auto* st = dynamic_cast<SetType*>(args[0])) {
        pt = {st}; rt = st; cf = builtin_copy_set; return true;
    }
    return false;
}

// ============================================================================
// length, ordinal, tag resolvers
// ============================================================================

// length resolver: [T] -> Int  or  List<T> -> Int  or  Map<K,V> -> Int  or  Set<T> -> Int
static bool resolve_length(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        pt = {at}; rt = compiler.intType(); cf = builtin_length_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        pt = {lt}; rt = compiler.intType(); cf = builtin_length_list; return true;
    }
    if (auto* mt = dynamic_cast<MapType*>(args[0])) {
        pt = {mt}; rt = compiler.intType(); cf = builtin_length_map; return true;
    }
    if (auto* st = dynamic_cast<SetType*>(args[0])) {
        pt = {st}; rt = compiler.intType(); cf = builtin_length_set; return true;
    }
    if (auto* pv = dynamic_cast<PersistentVectorType*>(args[0])) {
        pt = {pv}; rt = compiler.intType(); cf = builtin_length_pvec; return true;
    }
    if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
        pt = {pm}; rt = compiler.intType(); cf = builtin_length_pmap; return true;
    }
    return false;
}

// isEmpty resolver: length == 0 for every collection length covers; lists
// answer in O(1) (same as isNil) instead of forcing the whole list.
static bool resolve_isEmpty(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        pt = {at}; rt = compiler.boolType(); cf = builtin_isEmpty_array; return true;
    }
    if (auto* lt = dynamic_cast<ListType*>(args[0])) {
        pt = {lt}; rt = compiler.boolType(); cf = builtin_isNil_list; return true;
    }
    if (auto* mt = dynamic_cast<MapType*>(args[0])) {
        pt = {mt}; rt = compiler.boolType(); cf = builtin_isEmpty_map; return true;
    }
    if (auto* st = dynamic_cast<SetType*>(args[0])) {
        pt = {st}; rt = compiler.boolType(); cf = builtin_isEmpty_set; return true;
    }
    if (auto* pv = dynamic_cast<PersistentVectorType*>(args[0])) {
        pt = {pv}; rt = compiler.boolType(); cf = builtin_isEmpty_pvec; return true;
    }
    if (auto* pm = dynamic_cast<PersistentMapType*>(args[0])) {
        pt = {pm}; rt = compiler.boolType(); cf = builtin_isEmpty_pmap; return true;
    }
    return false;
}

// clear!: Array | Map | Set -> same container  -- mutating; removes every element
static bool resolve_clear_bang(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    (void)compiler;
    if (args.size() != 1) return false;
    if (auto* at = dynamic_cast<ArrayType*>(args[0])) {
        pt = {at}; rt = at; cf = builtin_clear_bang_array; return true;
    }
    if (auto* mt = dynamic_cast<MapType*>(args[0])) {
        pt = {mt}; rt = mt; cf = builtin_clear_bang_map; return true;
    }
    if (auto* st = dynamic_cast<SetType*>(args[0])) {
        pt = {st}; rt = st; cf = builtin_clear_bang_set; return true;
    }
    return false;
}

// --- ordinal (enum case index) ---

static void builtin_ordinal_enum(VM& vm, u16 dst, u16, u16 argBase) {
    auto* e = static_cast<Enum*>(vm.reg(argBase).o);
    vm.reg(dst).i = e->which_;
}

// Phase 2: DiscriminantEnum value IS the ordinal.
static void builtin_ordinal_discenum(VM& vm, u16 dst, u16, u16 argBase) {
    vm.reg(dst).i = vm.reg(argBase).i;
}

// Phase 3: NullablePtrEnum -- recover the void/data case index from the
// static type, then map (null -> voidIdx, non-null -> dataIdx).
static void builtin_ordinal_nullableptr(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    auto* et = static_cast<EnumType*>(tt->fields_[0]);
    int voidIdx = nullablePtrVoidCaseIndex(et);
    int dataIdx = (voidIdx == 0) ? 1 : 0;
    vm.reg(dst).i = vm.reg(argBase).o ? dataIdx : voidIdx;
}

// Phase 4g.6: Inline enum -- word 0 IS the discriminant.
static void builtin_ordinal_inline(VM& vm, u16 dst, u16, u16 argBase) {
    vm.reg(dst).i = vm.reg(argBase).i;
}

static bool resolve_ordinal(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    if (auto* et = dynamic_cast<EnumType*>(args[0])) {
        pt = {et};
        rt = compiler.intType();
        if (et->repr_ == Type::Repr::DiscriminantEnum)        cf = builtin_ordinal_discenum;
        else if (et->repr_ == Type::Repr::NullablePtrEnum)    cf = builtin_ordinal_nullableptr;
        else if (et->repr_ == Type::Repr::Inline)             cf = builtin_ordinal_inline;
        else                                                   cf = builtin_ordinal_enum;
        return true;
    }
    return false;
}

// --- tag (enum case name as Symbol) ---

static void builtin_tag_enum(VM& vm, u16 dst, u16, u16 argBase) {
    auto* e = static_cast<Enum*>(vm.reg(argBase).o);
    auto* et = static_cast<EnumType*>(e->type_);
    vm.reg(dst).s = const_cast<Symbol*>(et->cases_[e->which_].name);
}

// Phase 2: DiscriminantEnum -- value IS the case index, recover EnumType from primitive.
static void builtin_tag_discenum(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    auto* et = static_cast<EnumType*>(tt->fields_[0]);
    vm.reg(dst).s = const_cast<Symbol*>(et->cases_[vm.reg(argBase).i].name);
}

// Phase 3: NullablePtrEnum -- look up case name based on null vs non-null.
static void builtin_tag_nullableptr(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    auto* et = static_cast<EnumType*>(tt->fields_[0]);
    int voidIdx = nullablePtrVoidCaseIndex(et);
    int dataIdx = (voidIdx == 0) ? 1 : 0;
    int idx = vm.reg(argBase).o ? dataIdx : voidIdx;
    vm.reg(dst).s = const_cast<Symbol*>(et->cases_[idx].name);
}

// Phase 4g.6: Inline enum -- word 0 IS the discriminant.
static void builtin_tag_inline(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    auto* et = static_cast<EnumType*>(tt->fields_[0]);
    vm.reg(dst).s = const_cast<Symbol*>(et->cases_[vm.reg(argBase).i].name);
}

static bool resolve_tag(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    if (auto* et = dynamic_cast<EnumType*>(args[0])) {
        pt = {et};
        rt = compiler.symbolType();
        if (et->repr_ == Type::Repr::DiscriminantEnum)        cf = builtin_tag_discenum;
        else if (et->repr_ == Type::Repr::NullablePtrEnum)    cf = builtin_tag_nullableptr;
        else if (et->repr_ == Type::Repr::Inline)             cf = builtin_tag_inline;
        else                                                   cf = builtin_tag_enum;
        return true;
    }
    return false;
}

// ============================================================================
// toString builtins
// ============================================================================

static void builtin_toString_bool(VM& vm, u16 dst, u16, u16 argBase) {
    auto* result = new StringObj();
    result->s = rt::vmstr(vm.reg(argBase).i ? "true" : "false");
    registerNewObj(result);
    vm.reg(dst).o = result;
}

static void builtin_toString_int(VM& vm, u16 dst, u16, u16 argBase) {
    auto* result = new StringObj();
    result->s = rt::fmt("{}", vm.reg(argBase).i);
    registerNewObj(result);
    vm.reg(dst).o = result;
}

static void builtin_toString_float(VM& vm, u16 dst, u16, u16 argBase) {
    auto* result = new StringObj();
    result->s = rt::fmtFloat(vm.reg(argBase).f);
    registerNewObj(result);
    vm.reg(dst).o = result;
}

static void builtin_toString_symbol(VM& vm, u16 dst, u16, u16 argBase) {
    auto* result = new StringObj();
    result->s = vm.reg(argBase).s->str();
    registerNewObj(result);
    vm.reg(dst).o = result;
}

static void builtin_toString_obj(VM& vm, u16 dst, u16, u16 argBase) {
    Obj* obj = vm.reg(argBase).o;
    auto* result = new StringObj();
    result->s = obj ? obj->str() : rt::vmstr("nil");
    registerNewObj(result);
    vm.reg(dst).o = result;
}

// Phase 4f / 4g.6: handle all Inline-classified types -- Complex, Fraction,
// inline tuples/structs/enums -- with one handler that delegates to
// slotToString (which itself routes to wordsToString for the multi-word
// walk). Replaces the per-type Complex/Fraction inline handlers.
static void builtin_toString_inline(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    Type* t = tt->fields_[0];
    auto* result = new StringObj();
    result->s = slotToString(vm, argBase, t);
    registerNewObj(result);
    vm.reg(dst).o = result;
}

// Generic toString that recovers the static arg type from currentPrimitive()
// and dispatches through wordToString. Used for DiscriminantEnum (value is i64
// but printed via the static EnumType's case table).
static void builtin_toString_word(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    Type* t = tt->fields_[0];
    auto* result = new StringObj();
    result->s = wordToString(vm.reg(argBase), t);
    registerNewObj(result);
    vm.reg(dst).o = result;
}

static bool resolve_toString(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    Type* t = args[0];
    rt = compiler.stringType();
    pt = {t};
    if (t == compiler.boolType()) {
        cf = builtin_toString_bool; return true;
    }
    if (t == compiler.intType()) {
        cf = builtin_toString_int; return true;
    }
    if (t == compiler.floatType()) {
        cf = builtin_toString_float; return true;
    }
    if (t == compiler.symbolType()) {
        cf = builtin_toString_symbol; return true;
    }
    if (t && t->repr_ == Type::Repr::DiscriminantEnum) {
        cf = builtin_toString_word; return true;
    }
    // Phase 4g.6: Complex, Fraction, inline tuples/structs/enums all flow
    // through builtin_toString_inline (slotToString reads multi-word
    // payloads directly).
    if (t && t->repr_ == Type::Repr::Inline) {
        cf = builtin_toString_inline; return true;
    }
    if (t->isObjType()) {
        cf = builtin_toString_obj; return true;
    }
    return false;
}

// ============================================================================
// serialize / deserialize builtins (TZV1, value_serialize.cpp)
// ============================================================================

static void builtin_serialize(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    Type* t = tt->fields_[0];
    // Pin the root across encoding: forcing lazy list tails runs user code
    // that can drive a GC cycle, and every discovered object is reachable
    // from this root.
    GCObj* rootObj = (t->repr_ != Type::Repr::Inline && t->isObjType())
        ? vm.reg(argBase).o : nullptr;
    GCKeepAliveScope keep(vm, rootObj);
    Vec<u8> buf{rt::STLAllocator<u8>(rt::gCurrentAllocator)};
    serializeValue(&vm.reg(argBase), t, buf);
    auto* result = new BytesObj();   // self-registers
    result->data.assign(buf.begin(), buf.end());
    vm.reg(dst).o = result;
}

static bool resolve_serialize(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    if (!isSerializableType(args[0])) return false;
    pt = args;
    rt = compiler.bytesType();
    cf = builtin_serialize;
    return true;
}

static void builtin_deserialize(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    Type* t = tt->fields_[1];   // fields_ = { Bytes param, T type arg }
    auto* bytes = static_cast<BytesObj*>(vm.reg(argBase).o);
    u32 sw = strideForType(t);
    Vec<Word> out{rt::STLAllocator<Word>(rt::gCurrentAllocator)};
    out.resize(sw);
    deserializeValue(bytes->data.data(), bytes->data.size(), t, out.data());
    if (t->repr_ == Type::Repr::Inline) {
        if (t == gCurrentVM->complexType() || t == gCurrentVM->fractionType()) {
            // Codegen gave us a native 2-word result slot.
            vm.reg(dst) = out[0];
            vm.reg((u16)(dst + 1)) = out[1];
        } else {
            // Registered without acceptsInlineArgs: codegen unboxes the
            // returned heap composite into the multi-word result slot.
            vm.reg(dst).o = boxInlineDeepFrom(vm, t, out.data());
        }
    } else {
        vm.reg(dst) = out[0];
    }
}

static bool resolve_deserialize(Compiler& compiler, const std::vector<Type*>& args,
    const std::vector<Type*>& typeArgs,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1 || args[0] != compiler.bytesType()) return false;
    if (typeArgs.size() != 1 || !typeArgs[0]) return false;
    if (!isSerializableType(typeArgs[0])) return false;
    pt = args;
    rt = typeArgs[0];
    cf = builtin_deserialize;
    return true;
}

// ============================================================================
// typeName builtin -- first consumer of explicit call-site type args
// ============================================================================

// typeName<T>() String -- the display name of T. The type arg is smuggled
// through the monomorphized Primitive's type_ TupleType: params first, then
// explicit type args (here: no params, so T is fields_[0]).
static void builtin_typeName(VM& vm, u16 dst, u16, u16) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    Type* t = tt->fields_[0];
    auto* result = new StringObj();
    result->s = t->str();
    registerNewObj(result);
    vm.reg(dst).o = result;
}

static bool resolve_typeName(Compiler& compiler, const std::vector<Type*>& args,
    const std::vector<Type*>& typeArgs,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (!args.empty() || typeArgs.size() != 1 || !typeArgs[0]) return false;
    pt = {};
    rt = compiler.stringType();
    cf = builtin_typeName;
    return true;
}

// ============================================================================
// prettyString / prettyPrint builtins
// ============================================================================

// Shared body: render the first arg (any printable type, multi-word aware)
// at the width given by the optional second Int arg (default 80).
static VMString prettyArgToString(VM& vm, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    Type* t = tt->fields_[0];
    bool inlineMulti = t && t->repr_ == Type::Repr::Inline;
    u32 sw = inlineMulti ? (u32)t->sizeWords_ : 1u;
    if (sw == 0) sw = 1;
    i32 width = kPrettyDefaultWidth;
    if (tt->fields_.size() == 2) {
        width = (i32)vm.reg((u16)(argBase + sw)).i;
        if (width < 1) width = 1;
    }
    return prettyString(&vm.reg(argBase), t, width);
}

static void builtin_prettyString(VM& vm, u16 dst, u16, u16 argBase) {
    VMString s = prettyArgToString(vm, argBase);
    auto* result = new StringObj();
    result->s = std::move(s);
    registerNewObj(result);
    vm.reg(dst).o = result;
}

static void builtin_prettyPrint(VM& vm, u16 dst, u16, u16 argBase) {
    VMString s = prettyArgToString(vm, argBase);
    FILE* out = vm.printOutput();
    std::fprintf(out, "%.*s\n", (int)s.size(), s.data());
    vm.reg(dst).i = 0;
}

static bool prettyArgsOk(Compiler& compiler, const std::vector<Type*>& args) {
    if (args.size() < 1 || args.size() > 2) return false;
    if (args.size() == 2 && args[1] != compiler.intType()) return false;
    Type* t = args[0];
    if (!t) return false;
    // Same acceptance set as toString.
    return t == compiler.boolType() || t == compiler.intType()
        || t == compiler.floatType() || t == compiler.symbolType()
        || t->repr_ == Type::Repr::DiscriminantEnum
        || t->repr_ == Type::Repr::Inline
        || t->isObjType();
}

static bool resolve_prettyString(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (!prettyArgsOk(compiler, args)) return false;
    pt = args;
    rt = compiler.stringType();
    cf = builtin_prettyString;
    return true;
}

static bool resolve_prettyPrint(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (!prettyArgsOk(compiler, args)) return false;
    pt = args;
    rt = compiler.voidType();
    cf = builtin_prettyPrint;
    return true;
}

// ============================================================================
// fmt builtin
// ============================================================================

static void builtin_fmt(VM& vm, u16 dst, u16, u16 argBase) {
    Obj* fmtObj = vm.reg(argBase).o;
    Obj* tupObj = vm.reg(argBase + 1).o;
    auto* fmtStr = static_cast<StringObj*>(fmtObj);
    auto* tup = static_cast<Tuple*>(tupObj);
    auto* tt = static_cast<TupleType*>(tup->type_);

    const VMString& fmt = fmtStr->s;
    u32 numFields = tup->numFields_;
    u32 nextPos = 0; // next positional index for %^

    VMString result = rt::vmstr("");
    size_t len = fmt.size();
    for (size_t i = 0; i < len; ++i) {
        if (fmt[i] == '%' && i + 1 < len) {
            char next = fmt[i + 1];
            if (next == '%') {
                result += '%';
                ++i;
            } else if (next == '^') {
                if (nextPos < numFields) {
                    auto const& f = tt->layout_[nextPos];
                    if (f.sizeWords > 1) result += wordsToString(&tup->v[f.wordOffset], f.type);
                    else                 result += wordToString(tup->v[f.wordOffset], f.type);
                    ++nextPos;
                }
                ++i;
            } else if (next >= '0' && next <= '9') {
                u32 idx = (u32)(next - '0');
                if (idx < numFields) {
                    auto const& f = tt->layout_[idx];
                    if (f.sizeWords > 1) result += wordsToString(&tup->v[f.wordOffset], f.type);
                    else                 result += wordToString(tup->v[f.wordOffset], f.type);
                }
                ++i;
            } else {
                result += fmt[i];
            }
        } else {
            result += fmt[i];
        }
    }

    auto* resultObj = new StringObj();
    resultObj->s = std::move(result);
    registerNewObj(resultObj);
    vm.reg(dst).o = resultObj;
}

static bool resolve_fmt(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.empty() || args[0] != compiler.stringType()) return false;

    // Variadic form: fmt(String, v1, v2, ...) -- build TupleType from args[1..]
    // Also handles fmt(String) with zero variadic args
    TypeVec fields(rt::STLAllocator<Type*>(nullptr));
    for (size_t i = 1; i < args.size(); ++i)
        fields.push_back(args[i]);
    auto* tt = compiler.tupleType(fields);
    pt = {compiler.stringType(), tt};
    rt = compiler.stringType();
    cf = builtin_fmt;
    return true;
}

// ============================================================================
// print/println builtins
// ============================================================================

static void printArgs(VM& vm, u16 argc, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    FILE* out = vm.printOutput();

    // Phase 4g.6: walk via cumulative offset. Every Inline-classified type
    // arrives as a multi-word slot now (acceptsInlineArgs=true on the
    // print/println FuncInfo) -- Complex/Fraction, inline structs, inline
    // tuples, inline enums all share the same multi-word path via
    // slotToString. Non-Inline types (atoms, Obj*) are a single Word.
    u32 cumOffset = 0;
    for (u16 i = 0; i < argc; ++i) {
        if (i > 0) std::fputc(' ', out);
        Type* t = tt->fields_[i];
        bool inlineMulti = t && t->repr_ == Type::Repr::Inline;
        u32 sw = inlineMulti ? (u32)t->sizeWords_ : 1u;
        if (sw == 0) sw = 1;
        VMString s = inlineMulti
            ? slotToString(vm, (u16)(argBase + cumOffset), t)
            : wordToString(vm.reg((u16)(argBase + cumOffset)), t);
        std::fprintf(out, "%.*s", (int)s.size(), s.data());
        cumOffset += sw;
    }
}

static void builtin_print(VM& vm, u16 dst, u16 argc, u16 argBase) {
    printArgs(vm, argc, argBase);
    vm.reg(dst).i = 0;
}

static void builtin_println(VM& vm, u16 dst, u16 argc, u16 argBase) {
    printArgs(vm, argc, argBase);
    FILE* out = vm.printOutput();
    std::fputc('\n', out);
    std::fflush(out);
    vm.reg(dst).i = 0;
}

static bool resolve_print(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    pt = args;
    rt = compiler.voidType();
    cf = builtin_print;
    return true;
}

static bool resolve_println(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    pt = args;
    rt = compiler.voidType();
    cf = builtin_println;
    return true;
}

// ============================================================================
// hash builtins
// ============================================================================

static void builtin_hash_int(VM& vm, u16 dst, u16, u16 argBase) {
    vm.reg(dst).i = (i64)std::hash<i64>{}(vm.reg(argBase).i);
}

static void builtin_hash_float(VM& vm, u16 dst, u16, u16 argBase) {
    vm.reg(dst).i = (i64)std::hash<f64>{}(vm.reg(argBase).f);
}

static void builtin_hash_symbol(VM& vm, u16 dst, u16, u16 argBase) {
    vm.reg(dst).i = (i64)std::hash<const void*>{}(vm.reg(argBase).s);
}

static void builtin_hash_obj(VM& vm, u16 dst, u16, u16 argBase) {
    Obj* obj = vm.reg(argBase).o;
    Type* type = obj->type_;
    WordHash hasher{type};
    vm.reg(dst).i = (i64)hasher(vm.reg(argBase));
}

// Phase 4g.6: hash an inline composite arg directly out of its multi-word
// register slot, no box round-trip. Looks up the arg's type from the
// monomorphized Primitive (TupleType of paramTypes) so the walk knows the
// layout. Used for inline tuples/structs/enums, Complex, and Fraction --
// any Inline-classified type.
static void builtin_hash_inline(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    Type* t = tt->fields_[0];
    vm.reg(dst).i = (i64)hashWords(&vm.reg(argBase), t);
}

static bool resolve_hash(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    Type* t = args[0];
    rt = compiler.intType();
    pt = {t};
    if (t == compiler.intType() || t == compiler.boolType()) {
        cf = builtin_hash_int; return true;
    }
    if (t == compiler.floatType()) {
        cf = builtin_hash_float; return true;
    }
    if (t == compiler.symbolType()) {
        cf = builtin_hash_symbol; return true;
    }
    if (t && t->repr_ == Type::Repr::DiscriminantEnum) {
        cf = builtin_hash_int; return true;
    }
    // Phase 4g.6: Inline-classified types (Tuple/Struct/Enum + Complex/Fraction)
    // hash via hashWords on a multi-word slot. The resolver flags this overload
    // for native-inline arg passing via acceptsInlineArgs on the FuncInfo (see
    // registration block below).
    if (t && t->repr_ == Type::Repr::Inline) {
        cf = builtin_hash_inline; return true;
    }
    if (t->isObjType()) {
        cf = builtin_hash_obj; return true;
    }
    return false;
}

// ============================================================================
// any() and toAnyArray() builtins
// ============================================================================

// any(x) -- wrap a single value of any type into Any
//
// Phase 4g.27: with acceptsInlineArgs=true, Inline composite args arrive
// natively at argBase..argBase+sw-1; boxPayload turns them into a single
// heap Obj* that fits in AnyObj's 1-Word value_ slot.
static void builtin_any_single(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = vm.currentPrimitive();
    auto* ft = static_cast<FunctionType*>(prim->type_);
    Type* wrappedType = ft->argTypes_[0];
    auto* any = new AnyObj(vm.anyType());
    any->value_ = boxPayload(vm, wrappedType, &vm.reg(argBase));
    any->wrappedType_ = wrappedType;
    any->isObjType_ = storesObjPtr(wrappedType);
    // boxPayload already retained for caller ownership; transfer to any
    // without an extra retain.
    vm.reg(dst).o = any;
}

static bool resolve_any_single(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    pt = {args[0]};
    rt = compiler.anyType();
    cf = builtin_any_single;
    return true;
}

// any(x, y, ...) -- wrap multiple values into [Any]
//
// Phase 4g.13: heap Tuple now stores fields natively per layout. For Inline
// composite fields (multi-word) we re-box via boxPayload so each AnyObj's
// single-Word value_ slot can hold them.
static void builtin_any_variadic(VM& vm, u16 dst, u16, u16 argBase) {
    auto* tuple = static_cast<Tuple*>(vm.reg(argBase).o);
    auto* tupleType = static_cast<TupleType*>(tuple->type_);
    auto* anyArrayType = vm.arrayType(vm.anyType());
    auto* arr = new ObjArray(anyArrayType);
    size_t n = tuple->numFields_;
    arr->reserve(n);
    for (size_t i = 0; i < n; ++i) {
        auto const& f = tupleType->layout_[i];
        auto* any = new AnyObj(vm.anyType());
        any->wrappedType_ = f.type;
        any->isObjType_ = storesObjPtr(f.type) || (f.type && f.type->repr_ == Type::Repr::Inline);
        if (f.sizeWords > 1) {
            any->value_ = boxPayload(vm, f.type, &tuple->v[f.wordOffset]);
        } else {
            any->value_ = tuple->v[f.wordOffset];
        }
        arr->push(any);
    }
    vm.reg(dst).o = arr;
}

static bool resolve_any_variadic(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() < 2) return false;
    TypeVec fields(rt::STLAllocator<Type*>(nullptr));
    for (auto* a : args)
        fields.push_back(a);
    auto* tt = compiler.tupleType(fields);
    pt = {tt};
    rt = compiler.arrayType(compiler.anyType());
    cf = builtin_any_variadic;
    return true;
}

// toAnyArray(tuple) -- convert a tuple to [Any]
//
// Phase 4g.27: with acceptsInlineArgs=true, Inline tuples arrive as a
// multi-word native slot at argBase.., heap tuples as a 1-Word Tuple*.
// Read the field words from whichever storage the static type indicates.
static void builtin_toAnyArray(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = vm.currentPrimitive();
    auto* primTT = static_cast<TupleType*>(prim->type_);
    auto* tupleType = static_cast<TupleType*>(primTT->fields_[0]);
    Word const* base = nullptr;
    if (tupleType->repr_ == Type::Repr::Inline) {
        base = &vm.reg(argBase);
    } else {
        auto* tuple = static_cast<Tuple*>(vm.reg(argBase).o);
        base = &tuple->v[0];
    }
    auto* anyArrayType = vm.arrayType(vm.anyType());
    auto* arr = new ObjArray(anyArrayType);
    size_t n = tupleType->fields_.size();
    arr->reserve(n);
    for (size_t i = 0; i < n; ++i) {
        auto const& f = tupleType->layout_[i];
        auto* any = new AnyObj(vm.anyType());
        any->wrappedType_ = f.type;
        any->isObjType_ = storesObjPtr(f.type);
        any->value_ = boxPayload(vm, f.type, &base[f.wordOffset]);
        arr->push(any);
    }
    vm.reg(dst).o = arr;
}

static bool resolve_toAnyArray(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* tt = dynamic_cast<TupleType*>(args[0]);
    if (!tt) return false;
    pt = {tt};
    rt = compiler.arrayType(compiler.anyType());
    cf = builtin_toAnyArray;
    return true;
}

// ============================================================================
// gc builtin -- drain the deferred-delete queue
// ============================================================================

static void builtin_gc(VM& vm, u16 dst, u16, u16) {
    // Force a full synchronous tracing cycle. Under the post-ARC tracing GC
    // there is no separate deferred-delete queue to drain -- the cycle's
    // sweep phase is what frees garbage.
    vm.tracingGC().runFullCycle();
    vm.reg(dst).i = 0;
}

// ============================================================================
// __gc_trace_cycle builtin -- run one tracing-GC cycle (shadow mode)
// Returns the number of objects rooted by the cycle (lastRootCount). Useful
// for Phase 3b smoke tests: verifies the collector walks roots without
// crashing and produces a plausible count. Phase 3 keeps ARC as the actual
// reclaimer; the cycle here observes but does not free.
// ============================================================================

static void builtin_gc_trace_cycle(VM& vm, u16 dst, u16, u16) {
    vm.tracingGC().runFullCycle();
    vm.reg(dst).i = (i64)vm.tracingGC().lastRootCount();
}

// Returns lastBlackCount: total objects reached transitively from the roots.
static void builtin_gc_trace_blacks(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.tracingGC().lastBlackCount();
}

// Returns lastWhiteCount: objects on the all-objects list that were not
// reached by the last cycle (potential garbage from tracing's POV).
static void builtin_gc_trace_whites(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.tracingGC().lastWhiteCount();
}

// Phase 6 telemetry: each step() call measures its own wall-clock
// duration and accumulates into TracingGC counters. These builtins
// expose the counters so tests / dev tooling can verify that
// step-budget enforcement is actually working in practice.
//
// __gc_step_max_ns is the headline number: the longest single step
// observed since process start (or since the last reset). For an RT
// VM with stepBudgetNanos = 200 us, this should stay close to 200 us
// plus the overshoot bound (kCheckEvery * worstUnitCost ~ 2 us); a
// number orders-of-magnitude larger signals a fan-out-heavy
// gcScanChildren that should be made bounded in a follow-up.
static void builtin_gc_step_count(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.tracingGC().stepCount();
}
static void builtin_gc_step_max_ns(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.tracingGC().stepMaxNanos();
}
static void builtin_gc_step_sum_ns(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.tracingGC().stepSumNanos();
}
static void builtin_gc_cycles_completed(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.tracingGC().cyclesCompleted();
}
static void builtin_gc_reset_step_stats(VM& vm, u16 dst, u16, u16) {
    vm.tracingGC().resetStepStats();
    vm.reg(dst).i = 0;
}

// Driver-split variants: source = 0 Safepoint, 1 NrtTick, 2 RtTick, 3 Sync.
// Audio-thread max pause is __gc_step_max_ns_by_source(2) -- the single
// number that determines RT safety for a music app.
static void builtin_gc_step_count_by_source(VM& vm, u16 dst, u16, u16 argBase) {
    i64 src = vm.reg(argBase).i;
    if (src < 0 || src >= (i64)GCStepSource::kCount) { vm.reg(dst).i = 0; return; }
    vm.reg(dst).i = (i64)vm.tracingGC().stepCountBySource((GCStepSource)src);
}
static void builtin_gc_step_max_ns_by_source(VM& vm, u16 dst, u16, u16 argBase) {
    i64 src = vm.reg(argBase).i;
    if (src < 0 || src >= (i64)GCStepSource::kCount) { vm.reg(dst).i = 0; return; }
    vm.reg(dst).i = (i64)vm.tracingGC().stepMaxNanosBySource((GCStepSource)src);
}
static void builtin_gc_step_sum_ns_by_source(VM& vm, u16 dst, u16, u16 argBase) {
    i64 src = vm.reg(argBase).i;
    if (src < 0 || src >= (i64)GCStepSource::kCount) { vm.reg(dst).i = 0; return; }
    vm.reg(dst).i = (i64)vm.tracingGC().stepSumNanosBySource((GCStepSource)src);
}

// Read/write the per-VM step budget (used by all three drivers).
static void builtin_gc_get_step_budget_ns(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.gcStepBudgetNanos();
}
static void builtin_gc_set_step_budget_ns(VM& vm, u16 dst, u16, u16 argBase) {
    i64 ns = vm.reg(argBase).i;
    if (ns < 0) ns = 0;
    vm.setGCStepBudgetNanos((u64)ns);
    vm.reg(dst).i = 0;
}

// ---- Minimum Mutator Utilization (MMU) scheduler controls -----------------
// Enable/disable the utilization governor for this VM. Arg != 0 enables.
static void builtin_gc_mmu_set_enabled(VM& vm, u16 dst, u16, u16 argBase) {
    vm.setMMUEnabled(vm.reg(argBase).i != 0);
    vm.reg(dst).i = 0;
}
// Configure the target: (mutatorPermille, windowNanos). 900 = 90% mutator.
// Reconfiguring clears accumulated window history.
static void builtin_gc_mmu_set_target(VM& vm, u16 dst, u16, u16 argBase) {
    i64 permille = vm.reg(argBase).i;
    i64 windowNs = vm.reg(argBase + 1).i;
    if (permille < 0) permille = 0;
    if (permille > 1000) permille = 1000;
    if (windowNs < 1) windowNs = 1;
    vm.setMMUTarget((u32)permille, (u64)windowNs);
    vm.reg(dst).i = 0;
}
static void builtin_gc_mmu_enabled(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = vm.tracingGC().mmuGovernor().enabled() ? 1 : 0;
}
// Lowest mutator utilization (parts-per-thousand) observed over any sampled
// window since the last reset. The achieved-MMU number; should stay >= the
// configured target while enabled and not escalating.
static void builtin_gc_mmu_min_mutator_permille(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.tracingGC().mmuGovernor().minMutatorPermilleObserved();
}
// Count of urgency escalations (cap lifted because allocation outran the
// in-flight cycle). A health signal: frequent escalations mean the target is
// too strict for the allocation rate.
static void builtin_gc_mmu_escalations(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.tracingGC().mmuGovernor().escalations();
}
// Clear the governor's sliding window and observed-MMU low-water (keeps
// config). Useful to take a clean measurement after warm-up.
static void builtin_gc_mmu_reset(VM& vm, u16 dst, u16, u16) {
    vm.tracingGC().mmuGovernor().reset();
    vm.reg(dst).i = 0;
}

// ---- Graph-traversal limit knobs ------------------------------------------
// Per-VM limits on cycle-safe ==/hash/print/serialize traversals (see
// VMConfig). Public builtins in the setListPrintLimit family: getters return
// the current value, setters return the PREVIOUS value (handy for scoped
// save/restore). Setters clamp to >= 1.
static void builtin_get_graph_max_depth(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.graphMaxDepth();
}
static void builtin_set_graph_max_depth(VM& vm, u16 dst, u16, u16 argBase) {
    i64 old = (i64)vm.graphMaxDepth();
    vm.setGraphMaxDepth(vm.reg(argBase).i);
    vm.reg(dst).i = old;
}
static void builtin_get_lazy_force_limit(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = vm.lazyForceLimit();
}
static void builtin_set_lazy_force_limit(VM& vm, u16 dst, u16, u16 argBase) {
    i64 old = vm.lazyForceLimit();
    vm.setLazyForceLimit(vm.reg(argBase).i);
    vm.reg(dst).i = old;
}
static void builtin_get_print_max_depth(VM& vm, u16 dst, u16, u16) {
    vm.reg(dst).i = (i64)vm.printMaxDepth();
}
static void builtin_set_print_max_depth(VM& vm, u16 dst, u16, u16 argBase) {
    i64 old = (i64)vm.printMaxDepth();
    vm.setPrintMaxDepth(vm.reg(argBase).i);
    vm.reg(dst).i = old;
}

// Legacy name retained for .x tests written against the ARC era. Under the
// tracing GC there is no auto-release pool; just run a full cycle.
static void builtin_gc_drain_pool(VM& vm, u16 dst, u16, u16) {
    vm.tracingGC().runFullCycle();
    vm.reg(dst).i = 0;
}

// ============================================================================
// typeRepr builtin (Phase 0 debug helper)
// Prints the static type's representation classification.
// Usage: typeRepr(value)
// ============================================================================

static const char* reprName(Type::Repr r) {
    switch (r) {
        case Type::Repr::Atom:                 return "Atom";
        case Type::Repr::Pointer:              return "Pointer";
        case Type::Repr::DiscriminantEnum:     return "DiscriminantEnum";
        case Type::Repr::NullablePtrEnum:      return "NullablePtrEnum";
        case Type::Repr::UnwrappedTupleStruct: return "UnwrappedTupleStruct";
        case Type::Repr::Inline:               return "Inline";
        case Type::Repr::Heap:                 return "Heap";
    }
    return "?";
}

static void builtin_typeRepr(VM& vm, u16 dst, u16, u16 argBase) {
    auto* prim = static_cast<Primitive*>(vm.currentPrimitive());
    auto* tt = static_cast<TupleType*>(prim->type_);
    Type* t = tt->fields_[0];
    FILE* out = vm.printOutput();
    auto typeStr = t->str();
    std::fprintf(out, "%.*s: repr=%s sizeWords=%u value=%d recursive=%d",
        (int)typeStr.size(), typeStr.data(),
        reprName(t->repr_),
        (unsigned)t->sizeWords_,
        t->isValueType_ ? 1 : 0,
        t->isRecursive_ ? 1 : 0);
    // Phase 4g.1: surface inline-promotion eligibility for composites that
    // qualify but haven't yet been runtime-promoted.
    if (t->couldBeInline_) {
        std::fprintf(out, " inline=%u", (unsigned)t->inlineLayoutWords_);
    }

    // Print layout if available
    auto printLayout = [out](const Vec<FieldLayout>& layout) {
        if (layout.empty()) return;
        std::fprintf(out, " layout=[");
        for (size_t i = 0; i < layout.size(); ++i) {
            if (i > 0) std::fprintf(out, ",");
            auto fs = layout[i].type ? layout[i].type->str() : rt::vmstr("?");
            std::fprintf(out, "(@%u,%uw,%.*s)",
                (unsigned)layout[i].wordOffset,
                (unsigned)layout[i].sizeWords,
                (int)fs.size(), fs.data());
        }
        std::fprintf(out, "]");
    };
    if (auto* st = dynamic_cast<StructType*>(t)) printLayout(st->layout_);
    else if (auto* en = dynamic_cast<EnumType*>(t)) printLayout(en->layout_);
    else if (auto* tu = dynamic_cast<TupleType*>(t)) printLayout(tu->layout_);

    std::fputc('\n', out);
    std::fflush(out);
    vm.reg(dst).i = 0;
}

static bool resolve_typeRepr(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    pt = args;
    rt = compiler.voidType();
    cf = builtin_typeRepr;
    return true;
}

// ============================================================================
// disassemble builtin
// ============================================================================

static void builtin_disassemble(VM& vm, u16 dst, u16, u16 argBase) {
    auto* callable = static_cast<Callable*>(vm.reg(argBase).o);
    auto* lambda = dynamic_cast<Lambda*>(callable);
    if (lambda && lambda->codeBlock_) {
        disassembleCodeBlock(lambda->codeBlock_, vm.printOutput());
    } else {
        std::fprintf(vm.printOutput(), "[builtin function -- no bytecode]\n");
    }
    std::fflush(vm.printOutput());
    vm.reg(dst).i = 0;
}

static bool resolve_disassemble(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    // Accept any function type (FunctionType, LambdaType)
    if (!dynamic_cast<FunctionType*>(args[0]) && !dynamic_cast<TemplateLambdaType*>(args[0]))
        return false;
    pt = args;
    rt = compiler.voidType();
    cf = builtin_disassemble;
    return true;
}

// ============================================================================
// Persistent collection runtime builtins
// ============================================================================

// Copy one element of mutable array `a` (element type `et`) into the
// stride-packed slot `dst` (stride words). Mirrors arrayPushFromSlot in
// reverse, reading natively without boxing.
static void readArrayElemSlot(Obj* a, Type* et, size_t i, Word* dst) {
    switch (arrayBackendFor(et)) {
        case ArrayBackend::Int:   dst[0].i = static_cast<PodArray<i64>*>(a)->v[i]; return;
        case ArrayBackend::Float: dst[0].f = static_cast<PodArray<f64>*>(a)->v[i]; return;
        case ArrayBackend::Complex: {
            x64 const& x = static_cast<PodArray<x64>*>(a)->v[i];
            dst[0].f = x.real(); dst[1].f = x.imag(); return;
        }
        case ArrayBackend::Fraction: {
            r64 const& r = static_cast<PodArray<r64>*>(a)->v[i];
            dst[0].i = r.numer(); dst[1].i = r.denom(); return;
        }
        case ArrayBackend::Inline: {
            Word const* s = static_cast<InlineArray*>(a)->slot(i);
            u32 sw = strideForType(et);
            for (u32 w = 0; w < sw; ++w) dst[w] = s[w];
            return;
        }
        case ArrayBackend::Obj: dst[0].o = static_cast<ObjArray*>(a)->get(i); return;
    }
}

static void builtin_length_pvec(VM& vm, u16 dst, u16, u16 ab) {
    vm.reg(dst).i = (i64)static_cast<PVec*>(vm.reg(ab).o)->count_;
}

static void builtin_length_pmap(VM& vm, u16 dst, u16, u16 ab) {
    vm.reg(dst).i = (i64)static_cast<PMap*>(vm.reg(ab).o)->count_;
}

static void builtin_isEmpty_pvec(VM& vm, u16 dst, u16, u16 ab) {
    vm.reg(dst).i = (static_cast<PVec*>(vm.reg(ab).o)->count_ == 0) ? 1 : 0;
}

static void builtin_isEmpty_pmap(VM& vm, u16 dst, u16, u16 ab) {
    vm.reg(dst).i = (static_cast<PMap*>(vm.reg(ab).o)->count_ == 0) ? 1 : 0;
}

// push: #[T], T -> #[T]  (returns a NEW persistent vector)
static void builtin_push_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    vm.reg(dst).o = v->push(&vm.reg((u16)(ab + 1)));
}

// put: #[T], Int, T -> #[T]  (returns a NEW vector with element i replaced)
static void builtin_put_at_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    i64 raw = vm.reg((u16)(ab + 1)).i;
    if (v->count_ == 0) { vm.reg(dst).o = v; return; }
    u32 idx = (u32)((raw % (i64)v->count_ + (i64)v->count_) % (i64)v->count_);
    Word const* elem = &vm.reg((u16)(ab + 2));
    vm.reg(dst).o = v->assocN(idx, elem);
}

// get: #[K:V], K -> Option<V>
static void builtin_get_pmap(VM& vm, u16 dst, u16, u16 ab) {
    auto* m = static_cast<PMap*>(vm.reg(ab).o);
    auto* pmt = static_cast<PersistentMapType*>(m->type_);
    Type* vt = pmt->valueType_;
    auto* optType = vm.optionType(vt);
    Word const* val = m->get(&vm.reg((u16)(ab + 1)));
    bool found = (val != nullptr);
    u32 vS = strideForType(vt);
    if (optType->repr_ == Type::Repr::NullablePtrEnum) {
        vm.reg(dst).o = found ? val[0].o : nullptr;
        return;
    }
    if (optType->repr_ == Type::Repr::Inline) {
        if (found) {
            vm.reg(dst).i = 0;
            for (u32 i = 0; i < vS; ++i) vm.reg((u16)(dst + 1 + i)) = val[i];
        } else {
            vm.reg(dst).i = 1;
            for (u32 i = 0; i < vS; ++i) vm.reg((u16)(dst + 1 + i)).i = 0;
        }
        return;
    }
    auto* e = Enum::create(optType, found ? 0 : 1);
    if (found) {
        u32 sw = (vt && vt->sizeWords_ > 0) ? vt->sizeWords_ : 1;
        for (u32 i = 0; i < sw; ++i) e->v[i] = val[i];
    }
    vm.reg(dst).o = e;
}

// get: #[K:V], K, V -> V  (with default)
static void builtin_get_pmap_default(VM& vm, u16 dst, u16, u16 ab) {
    auto* m = static_cast<PMap*>(vm.reg(ab).o);
    auto* pmt = static_cast<PersistentMapType*>(m->type_);
    u32 kS = strideForType(pmt->keyType_);
    u32 vS = strideForType(pmt->valueType_);
    Word const* val = m->get(&vm.reg((u16)(ab + 1)));
    if (val) {
        for (u32 i = 0; i < vS; ++i) vm.reg((u16)(dst + i)) = val[i];
    } else {
        Word const* dflt = &vm.reg((u16)(ab + 1 + kS));
        for (u32 i = 0; i < vS; ++i) vm.reg((u16)(dst + i)) = dflt[i];
    }
}

// put: #[K:V], K, V -> #[K:V]  (returns a NEW persistent map)
static void builtin_put_pmap(VM& vm, u16 dst, u16, u16 ab) {
    auto* m = static_cast<PMap*>(vm.reg(ab).o);
    auto* pmt = static_cast<PersistentMapType*>(m->type_);
    u32 kS = strideForType(pmt->keyType_);
    Word const* key = &vm.reg((u16)(ab + 1));
    Word const* val = &vm.reg((u16)(ab + 1 + kS));
    vm.reg(dst).o = m->assoc(key, val);
}

// remove: #[K:V], K -> #[K:V]
static void builtin_remove_pmap(VM& vm, u16 dst, u16, u16 ab) {
    auto* m = static_cast<PMap*>(vm.reg(ab).o);
    vm.reg(dst).o = m->dissoc(&vm.reg((u16)(ab + 1)));
}

// contains: #[K:V], K -> Bool
static void builtin_contains_pmap(VM& vm, u16 dst, u16, u16 ab) {
    auto* m = static_cast<PMap*>(vm.reg(ab).o);
    vm.reg(dst).i = m->contains(&vm.reg((u16)(ab + 1))) ? 1 : 0;
}

// keys: #[K:V] -> #[K]   (values: -> #[V])
static void buildPVecFromPMap(VM& vm, u16 dst, PMap* m, bool wantValues) {
    auto* pmt = static_cast<PersistentMapType*>(m->type_);
    Type* kt = pmt->keyType_;
    Type* vt = pmt->valueType_;
    Type* elemT = wantValues ? vt : kt;
    u32 kS = strideForType(kt);
    u32 eS = strideForType(elemT);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    buf.reserve((size_t)m->count_ * eS);
    PMapIter it(m);
    while (Word const* pair = it.next()) {
        Word const* src = wantValues ? (pair + kS) : pair;
        for (u32 w = 0; w < eS; ++w) buf.push_back(src[w]);
    }
    auto* pvType = vm.persistentVectorType(elemT);
    vm.reg(dst).o = PVec::fromWords(pvType, buf.empty() ? nullptr : &buf[0], m->count_);
}

static void builtin_keys_pmap(VM& vm, u16 dst, u16, u16 ab) {
    buildPVecFromPMap(vm, dst, static_cast<PMap*>(vm.reg(ab).o), /*wantValues=*/false);
}

static void builtin_values_pmap(VM& vm, u16 dst, u16, u16 ab) {
    buildPVecFromPMap(vm, dst, static_cast<PMap*>(vm.reg(ab).o), /*wantValues=*/true);
}

// merge: #[K:V], #[K:V] -> #[K:V]  (right operand's keys win)
static void builtin_merge_pmap(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<PMap*>(vm.reg(ab).o);
    auto* b = static_cast<PMap*>(vm.reg((u16)(ab + 1)).o);
    auto* pmt = static_cast<PersistentMapType*>(a->type_);
    u32 kS = strideForType(pmt->keyType_);
    PMap* result = a;
    PMapIter it(b);
    while (Word const* pair = it.next()) {
        result = result->assoc(pair, pair + kS);
    }
    vm.reg(dst).o = result;
}

// toPersistentVector: [T] -> #[T]
static void builtin_to_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* arr = vm.reg(ab).o;
    auto* at = static_cast<ArrayType*>(arr->type_);
    Type* et = at->elemType_;
    u32 eS = strideForType(et);
    size_t n = getArraySize(vm, arr, et);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    buf.assign(n * eS, Word{});
    for (size_t i = 0; i < n; ++i) readArrayElemSlot(arr, et, i, &buf[i * eS]);
    auto* pvType = vm.persistentVectorType(et);
    vm.reg(dst).o = PVec::fromWords(pvType, n ? &buf[0] : nullptr, (u32)n);
}

// toArray: #[T] -> [T]
static void builtin_pvec_to_array(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    Type* et = v->elemType();
    auto* at = vm.arrayType(et);
    auto* result = makeEmptyArray(at);
    for (u32 i = 0; i < v->count_; ++i) {
        arrayPushFromSlot(vm, result, et, v->elemAt(i));
    }
    vm.reg(dst).o = result;
}

// toPersistentMap: [K:V] -> #[K:V]
static void builtin_to_pmap(VM& vm, u16 dst, u16, u16 ab) {
    auto* map = static_cast<MapObj*>(vm.reg(ab).o);
    auto* mt = static_cast<MapType*>(map->type_);
    auto* pmType = vm.persistentMapType(mt->keyType_, mt->valueType_);
    PMap* result = new PMap(pmType);
    u32 cap = map->capacity();
    for (u32 i = 0; i < cap; ++i) {
        if (map->slotState(i) != MapObj::SlotOccupied) continue;
        result = result->assoc(map->slotKey(i), map->slotVal(i));
    }
    vm.reg(dst).o = result;
}

// toMap: #[K:V] -> [K:V]
static void builtin_pmap_to_map(VM& vm, u16 dst, u16, u16 ab) {
    auto* m = static_cast<PMap*>(vm.reg(ab).o);
    auto* pmt = static_cast<PersistentMapType*>(m->type_);
    u32 kS = strideForType(pmt->keyType_);
    auto* mapType = vm.mapType(pmt->keyType_, pmt->valueType_);
    auto* result = new MapObj(mapType);
    PMapIter it(m);
    while (Word const* pair = it.next()) {
        result->insertOrUpdate(pair, pair + kS);
    }
    vm.reg(dst).o = result;
}

// Is it safe to stash an element of this type in a plain Vec<Word> buffer
// across a per-element user call? The buffer is invisible to the GC, so the
// only safe case is one whose packed words hold no Obj pointers; an Obj-bearing
// element only survives if something the GC *can* see still references it.
static inline bool pvecElemBufferSafe(Type* et, u32 stride) {
    return stride == 1 ? !storesObjPtrUnboxed(et) : !inlineHasObjPtr(et);
}

// map: #[T], (T)->U -> #[U]
static void builtin_map_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    Type* srcET = v->elemType();
    auto* fnType = static_cast<FunctionType*>(fn->type_);
    Type* resET = fnType->returnType_;
    auto* resType = vm.persistentVectorType(resET);
    u16 sb = vm.currentCodeBlock()->numRegs;
    u32 resStride = strideForType(resET);
    if (pvecElemBufferSafe(resET, resStride)) {
        // Non-Obj results: accumulate into a flat buffer and build the vector
        // once (transient-style), avoiding the per-element tail re-copy.
        GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});
        Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
        buf.reserve((size_t)v->count_ * resStride);
        for (u32 i = 0; i < v->count_; ++i) {
            placeLambdaArgSlot(vm, sb, v->elemAt(i), srcET);
            callOneArg(vm, fn, sb);
            for (u32 w = 0; w < resStride; ++w) buf.push_back(vm.reg((u16)(sb + w)));
        }
        vm.reg(dst).o = PVec::fromWords(resType, v->count_ ? &buf[0] : nullptr, v->count_);
        return;
    }
    // Obj-bearing results can't be parked in an unscanned buffer across a call;
    // keep them in the rooted, incrementally-rebuilt result vector.
    PVec* result = new PVec(resType);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn, (GCObj*)result});
    for (u32 i = 0; i < v->count_; ++i) {
        placeLambdaArgSlot(vm, sb, v->elemAt(i), srcET);
        callOneArg(vm, fn, sb);
        result = result->push(&vm.reg(sb));
        vm.gcKeepAliveUpdateTop((GCObj*)result);
    }
    vm.reg(dst).o = result;
}

// filter: #[T], (T)->Bool -> #[T]
static void builtin_filter_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    Type* et = v->elemType();
    auto* resType = static_cast<PersistentVectorType*>(v->type_);
    u32 sw = strideForType(et);
    // Kept elements are aliases into the rooted source `v`, so even Obj-bearing
    // ones stay reachable while buffered; build the result once at the end.
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});
    u16 sb = vm.currentCodeBlock()->numRegs;
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    u32 count = 0;
    for (u32 i = 0; i < v->count_; ++i) {
        Word const* elem = v->elemAt(i);
        placeLambdaArgSlot(vm, sb, elem, et);
        callOneArg(vm, fn, sb);
        if (vm.reg(sb).i) { for (u32 w = 0; w < sw; ++w) buf.push_back(elem[w]); ++count; }
    }
    vm.reg(dst).o = PVec::fromWords(resType, count ? &buf[0] : nullptr, count);
}

// fold: #[T], U, (U,T)->U -> U
static void builtin_fold_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* prim = vm.currentPrimitive();
    auto* primTT = static_cast<TupleType*>(prim->type_);
    Type* accT = primTT->fields_[1];
    u32 accSW = (accT && accT->sizeWords_ > 0) ? accT->sizeWords_ : 1;
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1 + accSW)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    Type* et = v->elemType();
    u16 sb = vm.currentCodeBlock()->numRegs;
    Word const* accSrc = &vm.reg((u16)(ab + 1));
    for (u32 i = 0; i < accSW; ++i) vm.reg((u16)(sb + i)) = accSrc[i];
    u16 elemSb = (u16)(sb + accSW);
    for (u32 i = 0; i < v->count_; ++i) {
        placeLambdaArgSlot(vm, elemSb, v->elemAt(i), et);
        callTwoArgs(vm, fn, sb);
    }
    for (u32 i = 0; i < accSW; ++i) vm.reg((u16)(dst + i)) = vm.reg((u16)(sb + i));
}

// --- conversion resolvers ---

static bool resolve_to_pvec(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* at = dynamic_cast<ArrayType*>(args[0]);
    if (!at) return false;
    pt = {at}; rt = compiler.persistentVectorType(at->elemType_); cf = builtin_to_pvec; return true;
}

static bool resolve_pvec_to_array(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(args[0]);
    if (!pv) return false;
    pt = {pv}; rt = compiler.arrayType(pv->elemType_); cf = builtin_pvec_to_array; return true;
}

static bool resolve_to_pmap(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* mt = dynamic_cast<MapType*>(args[0]);
    if (!mt) return false;
    pt = {mt}; rt = compiler.persistentMapType(mt->keyType_, mt->valueType_); cf = builtin_to_pmap; return true;
}

static bool resolve_pmap_to_map(Compiler& compiler, const std::vector<Type*>& args,
    std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (args.size() != 1) return false;
    auto* pm = dynamic_cast<PersistentMapType*>(args[0]);
    if (!pm) return false;
    pt = {pm}; rt = compiler.mapType(pm->keyType_, pm->valueType_); cf = builtin_pmap_to_map; return true;
}

// ============================================================================
// Persistent vector: higher-order / sequence builtins
//
// These are registered as additional overloads alongside the Array/List
// resolvers (resolution tries each), so the mutable resolvers are untouched.
// All build their result via PVec::fromWords from a stride-packed buffer, so
// one code path covers every element backend (atoms, Obj*, inline composites).
// ============================================================================

// Append element i of `v` (stride_ words) to `buf`.
static inline void pvecAppendElem(PVec* v, u32 i, Vec<Word>& buf) {
    Word const* e = v->elemAt(i);
    for (u32 w = 0; w < v->stride_; ++w) buf.push_back(e[w]);
}

// Build a persistent vector of element type `et` from a stride-packed buffer.
static inline PVec* pvecFromBuf(VM& vm, Type* et, Vec<Word>& buf, u32 count) {
    auto* pvType = vm.persistentVectorType(et);
    return PVec::fromWords(pvType, count ? &buf[0] : nullptr, count);
}

static void builtin_reverse_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    for (u32 i = v->count_; i-- > 0; ) pvecAppendElem(v, i, buf);
    vm.reg(dst).o = pvecFromBuf(vm, v->elemType(), buf, v->count_);
}

static void builtin_take_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    i64 n = vm.reg((u16)(ab + 1)).i;
    u32 take = n < 0 ? 0 : ((u32)n > v->count_ ? v->count_ : (u32)n);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    for (u32 i = 0; i < take; ++i) pvecAppendElem(v, i, buf);
    vm.reg(dst).o = pvecFromBuf(vm, v->elemType(), buf, take);
}

static void builtin_drop_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    i64 n = vm.reg((u16)(ab + 1)).i;
    u32 drop = n < 0 ? 0 : ((u32)n > v->count_ ? v->count_ : (u32)n);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    for (u32 i = drop; i < v->count_; ++i) pvecAppendElem(v, i, buf);
    vm.reg(dst).o = pvecFromBuf(vm, v->elemType(), buf, v->count_ - drop);
}

static void builtin_stride_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    i64 n = vm.reg((u16)(ab + 1)).i;
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    u32 count = 0;
    if (n > 0) for (u32 i = 0; i < v->count_; i += (u32)n) { pvecAppendElem(v, i, buf); ++count; }
    vm.reg(dst).o = pvecFromBuf(vm, v->elemType(), buf, count);
}

static void builtin_stutter_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    i64 n = vm.reg((u16)(ab + 1)).i;
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    u32 count = 0;
    if (n > 0) for (u32 i = 0; i < v->count_; ++i) for (i64 k = 0; k < n; ++k) { pvecAppendElem(v, i, buf); ++count; }
    vm.reg(dst).o = pvecFromBuf(vm, v->elemType(), buf, count);
}

static void builtin_cat_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<PVec*>(vm.reg(ab).o);
    auto* b = static_cast<PVec*>(vm.reg((u16)(ab + 1)).o);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    for (u32 i = 0; i < a->count_; ++i) pvecAppendElem(a, i, buf);
    for (u32 i = 0; i < b->count_; ++i) pvecAppendElem(b, i, buf);
    vm.reg(dst).o = pvecFromBuf(vm, a->elemType(), buf, a->count_ + b->count_);
}

// join: #[#[T]] -> #[T]  (flatten one level)
static void builtin_join_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* outer = static_cast<PVec*>(vm.reg(ab).o);
    auto* innerType = static_cast<PersistentVectorType*>(outer->elemType())->elemType_;
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    u32 count = 0;
    for (u32 i = 0; i < outer->count_; ++i) {
        auto* inner = static_cast<PVec*>(outer->elemAt(i)[0].o);
        for (u32 j = 0; j < inner->count_; ++j) { pvecAppendElem(inner, j, buf); ++count; }
    }
    vm.reg(dst).o = pvecFromBuf(vm, innerType, buf, count);
}

// flatten: #[#[...#[T]]] -> #[T]  (flatten all nesting levels)
static void flattenPVecInto(PVec* v, Type* leaf, Vec<Word>& buf, u32& count) {
    if (dynamic_cast<PersistentVectorType*>(v->elemType())) {
        for (u32 i = 0; i < v->count_; ++i)
            flattenPVecInto(static_cast<PVec*>(v->elemAt(i)[0].o), leaf, buf, count);
    } else {
        for (u32 i = 0; i < v->count_; ++i) { pvecAppendElem(v, i, buf); ++count; }
    }
}
static void builtin_flatten_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* prim = vm.currentPrimitive();
    Type* leaf = static_cast<PersistentVectorType*>(static_cast<TupleType*>(prim->type_)->fields_[0])->elemType_;
    while (auto* inner = dynamic_cast<PersistentVectorType*>(leaf)) leaf = inner->elemType_;
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    u32 count = 0;
    flattenPVecInto(v, leaf, buf, count);
    vm.reg(dst).o = pvecFromBuf(vm, leaf, buf, count);
}

// scan: #[T], U, (U,T)->U -> #[U]  (running accumulation incl. seed)
static void builtin_scan_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* prim = vm.currentPrimitive();
    Type* accT = static_cast<TupleType*>(prim->type_)->fields_[1];
    u32 accSW = (accT && accT->sizeWords_ > 0) ? accT->sizeWords_ : 1;
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1 + accSW)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    Type* accET = static_cast<FunctionType*>(fn->type_)->returnType_;
    Type* et = v->elemType();
    u16 sb = vm.currentCodeBlock()->numRegs;
    Word const* accSrc = &vm.reg((u16)(ab + 1));
    for (u32 i = 0; i < accSW; ++i) vm.reg((u16)(sb + i)) = accSrc[i];
    u16 elemSb = (u16)(sb + accSW);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    u32 accRSW = strideForType(accET);
    for (u32 w = 0; w < accRSW; ++w) buf.push_back(vm.reg((u16)(sb + w)));
    for (u32 i = 0; i < v->count_; ++i) {
        placeLambdaArgSlot(vm, elemSb, v->elemAt(i), et);
        callTwoArgs(vm, fn, sb);
        for (u32 w = 0; w < accRSW; ++w) buf.push_back(vm.reg((u16)(sb + w)));
    }
    vm.reg(dst).o = pvecFromBuf(vm, accET, buf, v->count_ + 1);
}

// scan1: #[T], (T,T)->T -> #[T]
static void builtin_scan1_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    Type* et = v->elemType();
    u32 sw = strideForType(et);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    if (v->count_ == 0) { vm.reg(dst).o = pvecFromBuf(vm, et, buf, 0); return; }
    u16 sb = vm.currentCodeBlock()->numRegs;
    u16 elemSb = (u16)(sb + sw);
    Word const* e0 = v->elemAt(0);
    for (u32 w = 0; w < sw; ++w) { vm.reg((u16)(sb + w)) = e0[w]; buf.push_back(e0[w]); }
    for (u32 i = 1; i < v->count_; ++i) {
        placeLambdaArgSlot(vm, elemSb, v->elemAt(i), et);
        callTwoArgs(vm, fn, sb);
        for (u32 w = 0; w < sw; ++w) buf.push_back(vm.reg((u16)(sb + w)));
    }
    vm.reg(dst).o = pvecFromBuf(vm, et, buf, v->count_);
}

// fold1: #[T], (T,T)->T -> T
static void builtin_fold1_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    Type* et = v->elemType();
    u32 sw = strideForType(et);
    u16 sb = vm.currentCodeBlock()->numRegs;
    u16 elemSb = (u16)(sb + sw);
    if (v->count_ == 0) { vm.reg(dst).i = 0; return; }
    Word const* e0 = v->elemAt(0);
    for (u32 w = 0; w < sw; ++w) vm.reg((u16)(sb + w)) = e0[w];
    for (u32 i = 1; i < v->count_; ++i) {
        placeLambdaArgSlot(vm, elemSb, v->elemAt(i), et);
        callTwoArgs(vm, fn, sb);
    }
    for (u32 w = 0; w < sw; ++w) vm.reg((u16)(dst + w)) = vm.reg((u16)(sb + w));
}

// find: #[T], (T)->Bool -> Int  (index of first match, or -1)
static void builtin_find_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    Type* et = v->elemType();
    u16 sb = vm.currentCodeBlock()->numRegs;
    i64 found = -1;
    for (u32 i = 0; i < v->count_; ++i) {
        placeLambdaArgSlot(vm, sb, v->elemAt(i), et);
        callOneArg(vm, fn, sb);
        if (vm.reg(sb).i) { found = (i64)i; break; }
    }
    vm.reg(dst).i = found;
}

// takeWhile / dropWhile: #[T], (T)->Bool -> #[T]
static void builtin_takeWhile_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    Type* et = v->elemType();
    u16 sb = vm.currentCodeBlock()->numRegs;
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    u32 count = 0;
    for (u32 i = 0; i < v->count_; ++i) {
        placeLambdaArgSlot(vm, sb, v->elemAt(i), et);
        callOneArg(vm, fn, sb);
        if (!vm.reg(sb).i) break;
        pvecAppendElem(v, i, buf); ++count;
    }
    vm.reg(dst).o = pvecFromBuf(vm, et, buf, count);
}

static void builtin_dropWhile_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    Type* et = v->elemType();
    u16 sb = vm.currentCodeBlock()->numRegs;
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    u32 count = 0;
    bool dropping = true;
    for (u32 i = 0; i < v->count_; ++i) {
        if (dropping) {
            placeLambdaArgSlot(vm, sb, v->elemAt(i), et);
            callOneArg(vm, fn, sb);
            if (vm.reg(sb).i) continue;
            dropping = false;
        }
        pvecAppendElem(v, i, buf); ++count;
    }
    vm.reg(dst).o = pvecFromBuf(vm, et, buf, count);
}

// Write a 2-field tuple into the stride slot `dst` (strideForType(tt) words),
// copying field payloads natively from stride-packed sources.
static void writePVecTupleSlot(TupleType* tt, Word const* fa, Word const* fb, Word* dst) {
    auto const& f0 = tt->layout_[0];
    auto const& f1 = tt->layout_[1];
    if (tt->repr_ == Type::Repr::Inline) {
        for (u32 k = 0; k < tt->sizeWords_; ++k) dst[k].i = 0;
        for (u32 w = 0; w < f0.sizeWords; ++w) dst[f0.wordOffset + w] = fa[w];
        for (u32 w = 0; w < f1.sizeWords; ++w) dst[f1.wordOffset + w] = fb[w];
    } else {
        auto* tup = Tuple::create(tt, 2);
        for (u32 w = 0; w < f0.sizeWords; ++w) tup->v[f0.wordOffset + w] = fa[w];
        for (u32 w = 0; w < f1.sizeWords; ++w) tup->v[f1.wordOffset + w] = fb[w];
        dst[0].o = tup;
    }
}

// zip: #[T], #[U] -> #[(T,U)]
static void builtin_zip_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* a = static_cast<PVec*>(vm.reg(ab).o);
    auto* b = static_cast<PVec*>(vm.reg((u16)(ab + 1)).o);
    Type* etA = a->elemType(); Type* etB = b->elemType();
    Vec<Type*> fields((rt::STLAllocator<Type*>(nullptr)));
    fields.push_back(etA); fields.push_back(etB);
    auto* tt = vm.tupleType(fields);
    u32 ts = strideForType(tt);
    u32 n = a->count_ < b->count_ ? a->count_ : b->count_;
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    buf.assign((size_t)n * ts, Word{});
    for (u32 i = 0; i < n; ++i) writePVecTupleSlot(tt, a->elemAt(i), b->elemAt(i), &buf[(size_t)i * ts]);
    vm.reg(dst).o = pvecFromBuf(vm, tt, buf, n);
}

// enumerate: #[T] -> #[(Int,T)]
static void builtin_enumerate_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    Type* et = v->elemType();
    Vec<Type*> fields((rt::STLAllocator<Type*>(nullptr)));
    fields.push_back(vm.intType()); fields.push_back(et);
    auto* tt = vm.tupleType(fields);
    u32 ts = strideForType(tt);
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    buf.assign((size_t)v->count_ * ts, Word{});
    for (u32 i = 0; i < v->count_; ++i) {
        Word idx; idx.i = (i64)i;
        writePVecTupleSlot(tt, &idx, v->elemAt(i), &buf[(size_t)i * ts]);
    }
    vm.reg(dst).o = pvecFromBuf(vm, tt, buf, v->count_);
}

// Gather elements at the given indices into a new persistent vector.
static PVec* pvecGather(VM& vm, PVec* v, std::vector<u32> const& idx) {
    Vec<Word> buf((rt::STLAllocator<Word>(rt::gCurrentAllocator)));
    for (u32 i : idx) pvecAppendElem(v, i, buf);
    return pvecFromBuf(vm, v->elemType(), buf, (u32)idx.size());
}

// Natural-order comparison of two 1-word elements (Int/Float/String).
static bool pvecNatLess(Word a, Word b, Type* et, VM& vm) {
    if (et == vm.floatType()) return a.f < b.f;
    if (et == vm.stringType()) return static_cast<StringObj*>(a.o)->s < static_cast<StringObj*>(b.o)->s;
    return a.i < b.i;  // Int / Bool / Symbol-by-id
}

// sort: #[T] -> #[T] (natural) ; #[T], (T,T)->Bool -> #[T] (by comparator)
static void builtin_sort_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    Type* et = v->elemType();
    std::vector<u32> idx(v->count_);
    for (u32 i = 0; i < v->count_; ++i) idx[i] = i;
    std::stable_sort(idx.begin(), idx.end(), [&](u32 x, u32 y) {
        return pvecNatLess(v->elemAt(x)[0], v->elemAt(y)[0], et, vm);
    });
    vm.reg(dst).o = pvecGather(vm, v, idx);
}

// sort by comparator and grade (indices) share the lambda-driven comparison.
static void sortByComparator(VM& vm, PVec* v, Callable* fn, std::vector<u32>& idx) {
    Type* et = v->elemType();
    u32 sw = strideForType(et);
    u16 sb = vm.currentCodeBlock()->numRegs;
    std::stable_sort(idx.begin(), idx.end(), [&](u32 x, u32 y) {
        placeLambdaArgSlot(vm, sb, v->elemAt(x), et);
        placeLambdaArgSlot(vm, (u16)(sb + sw), v->elemAt(y), et);
        callTwoArgs(vm, fn, sb);
        return vm.reg(sb).i != 0;
    });
}

static void builtin_sort_by_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    std::vector<u32> idx(v->count_);
    for (u32 i = 0; i < v->count_; ++i) idx[i] = i;
    sortByComparator(vm, v, fn, idx);
    vm.reg(dst).o = pvecGather(vm, v, idx);
}

// grade: #[T], (T,T)->Bool -> [Int]  (permutation that sorts; mutable array)
static void builtin_grade_pvec(VM& vm, u16 dst, u16, u16 ab) {
    auto* v = static_cast<PVec*>(vm.reg(ab).o);
    auto* fn = static_cast<Callable*>(vm.reg((u16)(ab + 1)).o);
    GCKeepAliveScope keep(vm, {(GCObj*)v, (GCObj*)fn});  // args cleared from stack map
    std::vector<u32> idx(v->count_);
    for (u32 i = 0; i < v->count_; ++i) idx[i] = i;
    sortByComparator(vm, v, fn, idx);
    auto* arr = new PodArray<i64>(vm.arrayType(vm.intType()));
    arr->v.resize(idx.size());
    for (size_t i = 0; i < idx.size(); ++i) arr->v[i] = (i64)idx[i];
    vm.reg(dst).o = arr;
}

// --- resolvers (registered as extra overloads alongside Array/List) ---

static bool resolve_reverse_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 1) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    pt = {pv}; rt = pv; cf = builtin_reverse_pvec; return true;
}
// take/drop/stride/stutter: #[T], Int -> #[T]
static bool resolve_pvec_int(const std::vector<Type*>& a, Compiler& c, std::vector<Type*>& pt, Type*& rt, CFun& cf, CFun fn) {
    if (a.size() != 2 || a[1] != c.intType()) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    pt = {pv, c.intType()}; rt = pv; cf = fn; return true;
}
static bool resolve_take_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) { return resolve_pvec_int(a, c, pt, rt, cf, builtin_take_pvec); }
static bool resolve_drop_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) { return resolve_pvec_int(a, c, pt, rt, cf, builtin_drop_pvec); }
static bool resolve_stride_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) { return resolve_pvec_int(a, c, pt, rt, cf, builtin_stride_pvec); }
static bool resolve_stutter_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) { return resolve_pvec_int(a, c, pt, rt, cf, builtin_stutter_pvec); }

static bool resolve_cat_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 2) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv || a[1] != pv) return false;
    pt = {pv, pv}; rt = pv; cf = builtin_cat_pvec; return true;
}
static bool resolve_join_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 1) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    auto* inner = dynamic_cast<PersistentVectorType*>(pv->elemType_); if (!inner) return false;
    pt = {pv}; rt = c.persistentVectorType(inner->elemType_); cf = builtin_join_pvec; return true;
}
static bool resolve_flatten_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 1) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    Type* leaf = pv->elemType_; bool nested = false;
    while (auto* in = dynamic_cast<PersistentVectorType*>(leaf)) { leaf = in->elemType_; nested = true; }
    if (!nested) return false;
    pt = {pv}; rt = c.persistentVectorType(leaf); cf = builtin_flatten_pvec; return true;
}
static bool resolve_scan_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 3) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    auto* ft = dynamic_cast<FunctionType*>(a[2]);
    if (!ft || ft->argTypes_.size() != 2 || ft->argTypes_[0] != a[1] || ft->returnType_ != a[1] || ft->argTypes_[1] != pv->elemType_) return false;
    pt = {pv, a[1], a[2]}; rt = c.persistentVectorType(a[1]); cf = builtin_scan_pvec; return true;
}
static bool resolve_scan1_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 2) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    auto* ft = dynamic_cast<FunctionType*>(a[1]); Type* et = pv->elemType_;
    if (!ft || ft->argTypes_.size() != 2 || ft->argTypes_[0] != et || ft->argTypes_[1] != et || ft->returnType_ != et) return false;
    pt = {pv, a[1]}; rt = pv; cf = builtin_scan1_pvec; return true;
}
static bool resolve_fold1_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 2) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    auto* ft = dynamic_cast<FunctionType*>(a[1]); Type* et = pv->elemType_;
    if (!ft || ft->argTypes_.size() != 2 || ft->argTypes_[0] != et || ft->argTypes_[1] != et || ft->returnType_ != et) return false;
    pt = {pv, a[1]}; rt = et; cf = builtin_fold1_pvec; return true;
}
static bool resolve_find_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 2) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    auto* ft = dynamic_cast<FunctionType*>(a[1]);
    if (!ft || ft->argTypes_.size() != 1 || ft->returnType_ != c.boolType() || ft->argTypes_[0] != pv->elemType_) return false;
    pt = {pv, a[1]}; rt = c.intType(); cf = builtin_find_pvec; return true;
}
static bool resolve_takeWhile_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 2) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    auto* ft = dynamic_cast<FunctionType*>(a[1]);
    if (!ft || ft->argTypes_.size() != 1 || ft->returnType_ != c.boolType() || ft->argTypes_[0] != pv->elemType_) return false;
    pt = {pv, a[1]}; rt = pv; cf = builtin_takeWhile_pvec; return true;
}
static bool resolve_dropWhile_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 2) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    auto* ft = dynamic_cast<FunctionType*>(a[1]);
    if (!ft || ft->argTypes_.size() != 1 || ft->returnType_ != c.boolType() || ft->argTypes_[0] != pv->elemType_) return false;
    pt = {pv, a[1]}; rt = pv; cf = builtin_dropWhile_pvec; return true;
}
static bool resolve_zip_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 2) return false;
    auto* pa = dynamic_cast<PersistentVectorType*>(a[0]);
    auto* pb = dynamic_cast<PersistentVectorType*>(a[1]);
    if (!pa || !pb) return false;
    Vec<Type*> fields((rt::STLAllocator<Type*>(nullptr)));
    fields.push_back(pa->elemType_); fields.push_back(pb->elemType_);
    auto* tt = c.tupleType(fields);
    pt = {pa, pb}; rt = c.persistentVectorType(tt); cf = builtin_zip_pvec; return true;
}
static bool resolve_enumerate_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 1) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    Vec<Type*> fields((rt::STLAllocator<Type*>(nullptr)));
    fields.push_back(c.intType()); fields.push_back(pv->elemType_);
    auto* tt = c.tupleType(fields);
    pt = {pv}; rt = c.persistentVectorType(tt); cf = builtin_enumerate_pvec; return true;
}
static bool resolve_sort_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() == 1) {
        auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
        Type* et = pv->elemType_;
        if (et != c.intType() && et != c.floatType() && et != c.stringType()) return false;
        pt = {pv}; rt = pv; cf = builtin_sort_pvec; return true;
    }
    if (a.size() == 2) {
        auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
        auto* ft = dynamic_cast<FunctionType*>(a[1]); Type* et = pv->elemType_;
        if (!ft || ft->argTypes_.size() != 2 || ft->argTypes_[0] != et || ft->argTypes_[1] != et || ft->returnType_ != c.boolType()) return false;
        pt = {pv, a[1]}; rt = pv; cf = builtin_sort_by_pvec; return true;
    }
    return false;
}
static bool resolve_grade_pvec(Compiler& c, const std::vector<Type*>& a, std::vector<Type*>& pt, Type*& rt, CFun& cf) {
    if (a.size() != 2) return false;
    auto* pv = dynamic_cast<PersistentVectorType*>(a[0]); if (!pv) return false;
    auto* ft = dynamic_cast<FunctionType*>(a[1]); Type* et = pv->elemType_;
    if (!ft || ft->argTypes_.size() != 2 || ft->argTypes_[0] != et || ft->argTypes_[1] != et || ft->returnType_ != c.boolType()) return false;
    pt = {pv, a[1]}; rt = c.arrayType(c.intType()); cf = builtin_grade_pvec; return true;
}

// ============================================================================
// Registration
// ============================================================================

void registerBuiltinFunctions(Compiler& compiler,
    std::unordered_map<std::string, std::deque<FuncInfo>>& functions)
{
    // Register sub-module builtins
    registerMathBuiltins(compiler, functions);
    registerArrayBuiltins(compiler, functions);
    registerListGenBuiltins(compiler, functions);
    registerBytesBuiltins(compiler, functions);
    registerActorBuiltins(compiler, functions);
    registerIoBuiltins(compiler, functions);
    registerFftBuiltins(compiler, functions);

    // --- Collection builtins (template-resolved) ---
    // Phase 4g.27: all higher-order builtins now use the native multi-word
    // ABI at the call boundary. Args/returns that are Inline composites
    // (Complex/Fraction/Tuple/Struct/Enum) travel as sizeWords_-wide
    // register windows -- no box-then-unbox round-trip at the boundary.
    registerTemplate(compiler, functions, "reverse",   resolve_reverse_a, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "pop",       resolve_pop_a,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "muss",      resolve_muss_a,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "sort",      resolve_sort,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "grade",     resolve_grade,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "take",      resolve_take,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "drop",      resolve_drop,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "stride",    resolve_stride,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "stutter",   resolve_stutter,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "repeat",    resolve_repeat,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "cat",       resolve_cat,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "join",      resolve_join,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "sum",       resolve_sum,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "product",   resolve_product,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "mean",      resolve_mean,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "min",       resolve_min_reduce, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "max",       resolve_max_reduce, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "sums",      resolve_sums,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "products",  resolve_products,  /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "mins",      resolve_mins,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "maxs",      resolve_maxs,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "any",       resolve_any,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "all",       resolve_all,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "clump",     resolve_clump,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "toSet",     resolve_toSet,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "fromCodePoints", resolve_fromCodePoints, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "flatten",   resolve_flatten,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "map",       resolve_map,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "filter",    resolve_filter,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "fold",      resolve_fold,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "scan",      resolve_scan,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "fold1",     resolve_fold1,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "scan1",     resolve_scan1,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "find",      resolve_find,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "iter",      resolve_iter,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "takeWhile", resolve_takeWhile, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "dropWhile", resolve_dropWhile, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "zip",       resolve_zip,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "enumerate", resolve_enumerate, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "cyc",       resolve_cyc,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "ncyc",      resolve_ncyc,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "hang",      resolve_hang,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "head",      resolve_head,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "tail",      resolve_tail,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "cons",      resolve_cons,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "push",      resolve_push,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    // Mutating array variants (replace `push`/`pop` with `push!`/`pop!`).
    registerTemplate(compiler, functions, "push!",     resolve_push_bang, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "pop!",      resolve_pop_bang,  /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "append!",   resolve_append_bang, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "isNil",     resolve_isNil,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "notNil",    resolve_notNil,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "length",    resolve_length,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "isEmpty",   resolve_isEmpty,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    // Mutating: empties an Array/Map/Set in place.
    registerTemplate(compiler, functions, "clear!",    resolve_clear_bang, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    // Phase 4g.6: ordinal/tag only read the discriminant (word 0); for
    // Inline enums that lets us skip the per-call box-then-read.
    registerTemplate(compiler, functions, "ordinal",   resolve_ordinal, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "tag",       resolve_tag,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    registerTemplate(compiler, functions, "toList",    resolve_toList_array,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "toList",    resolve_toList_coroutine, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "codePoints", resolve_codePoints,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "collect",   resolve_collect,          /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "pick",      resolve_pick,             /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "picks",     resolve_picks,            /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- Map builtins ---
    // Phase 4g.11: Map keys/values are stored natively (multi-word for inline
    // composites) so the builtins read args as multi-word slots.
    registerTemplate(compiler, functions, "get",          resolve_get_map,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "getOrDefault", resolve_get_or_default, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "getOrElse",    resolve_get_or_else,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "put",          resolve_put,        /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    // put! also covers arrays; at is the array read counterpart, so at/put!
    // work uniformly over arrays and user indexable types (4.12).
    registerTemplate(compiler, functions, "put!",         resolve_put_bang,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "at",           resolve_at,         /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "remove",       resolve_remove,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "remove!",      resolve_remove_bang, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "contains",     resolve_contains,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "keys",         resolve_keys,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "values",       resolve_values,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "pairs",        resolve_pairs,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "merge",        resolve_merge,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "mergeIfAbsent",  resolve_merge_if_absent,  /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "mergeIfPresent", resolve_merge_if_present, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- Option builtins ---
    // Phase 4g.6: Inline Option dispatches to *_inline variants that read
    // discriminant + payload directly from the multi-word slot. Auto-map
    // sites unbox container elements before the call (see genAutoMapCall),
    // so `[Option<Int>] @ unwrap` works.
    registerTemplate(compiler, functions, "unwrap",       resolve_unwrap,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "unwrapOr",     resolve_unwrapOr, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "isSome",       resolve_isSome,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "isNone",       resolve_isNone,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- Coroutine builtins ---
    // Phase 4g.12: yield/next handle inline composite yield types natively.
    registerTemplate(compiler, functions, "next",         resolve_next,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "yield",        resolve_yield,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "yieldAll",     resolve_yieldAll, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- Async/await builtins ---
    registerTemplate(compiler, functions, "await",        resolve_await,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "ready",        resolve_ready,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "delay",        resolve_delay,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- Set builtins ---
    // Phase 4g.11: Set elements are stored natively (multi-word for inline
    // composites). The Map "remove"/"contains" templates above also handle
    // Set arguments through the shared resolvers.
    registerTemplate(compiler, functions, "add",          resolve_add_set,         /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    // Mutating set variants.
    registerTemplate(compiler, functions, "insert!",      resolve_insert_bang_set, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "pop!",         resolve_pop_bang_set,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "union",        resolve_union,           /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "intersection", resolve_intersection,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "difference",   resolve_difference,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "toArray",      resolve_toArray_set,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- persistent collection conversions ---
    registerTemplate(compiler, functions, "toPersistentVector", resolve_to_pvec,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "toArray",            resolve_pvec_to_array, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "toPersistentMap",    resolve_to_pmap,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "toMap",              resolve_pmap_to_map,  /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- persistent vector higher-order / sequence builtins (extra overloads) ---
    registerTemplate(compiler, functions, "reverse",   resolve_reverse_pvec,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "take",      resolve_take_pvec,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "drop",      resolve_drop_pvec,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "stride",    resolve_stride_pvec,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "stutter",   resolve_stutter_pvec,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "cat",       resolve_cat_pvec,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "join",      resolve_join_pvec,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "flatten",   resolve_flatten_pvec,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "scan",      resolve_scan_pvec,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "scan1",     resolve_scan1_pvec,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "fold1",     resolve_fold1_pvec,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "find",      resolve_find_pvec,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "takeWhile", resolve_takeWhile_pvec, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "dropWhile", resolve_dropWhile_pvec, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "zip",       resolve_zip_pvec,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "enumerate", resolve_enumerate_pvec, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "sort",      resolve_sort_pvec,      /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "grade",     resolve_grade_pvec,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- hash builtin ---
    // Phase 4g.6: hash resolves builtin_hash_inline for Inline-classified
    // types and reads its arg directly out of a multi-word slot.
    registerTemplate(compiler, functions, "hash",         resolve_hash, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- toString builtin ---
    // Phase 4g.6: toString reads inline composites natively via slotToString.
    registerTemplate(compiler, functions, "toString",     resolve_toString, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "prettyString", resolve_prettyString, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "prettyPrint",  resolve_prettyPrint,  /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplateEx(compiler, functions, "typeName",   resolve_typeName,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "serialize",    resolve_serialize,    /*rtSafe=*/false, /*acceptsInlineArgs=*/true);
    registerTemplateEx(compiler, functions, "deserialize", resolve_deserialize, /*rtSafe=*/false, /*acceptsInlineArgs=*/false);

    // --- copy: shallow copy of Array, Map, or Set ---
    registerTemplate(compiler, functions, "copy",         resolve_copy,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- fmt builtin ---
    registerTemplate(compiler, functions, "fmt",          resolve_fmt,         /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- print/println builtins (allowed on RT for debugging) ---
    // Phase 4g.6: opted in to inline-composite arg passing (printArgs reads
    // multi-word inline slots directly via slotToString).
    registerTemplate(compiler, functions, "print",        resolve_print,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "println",      resolve_println, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- panic builtin: print the message and halt (unwrap-on-none's trap
    // with a caller-supplied message) ---
    registerOne(compiler, functions, "panic", compiler.voidType(),
        {compiler.stringType()}, builtin_panic, /*pure=*/false, /*rtSafe=*/true);

    // --- disassemble builtin (not RT-safe: writes to stdout) ---
    registerTemplate(compiler, functions, "disassemble",  resolve_disassemble, /*rtSafe=*/false, /*acceptsInlineArgs=*/true);

    // --- typeRepr builtin (Phase 0 debug helper, not RT-safe: writes to stdout) ---
    // Phase 4g.6: typeRepr only looks at the static type, never reads the
    // arg's value. Skip the boxing for inline composites.
    registerTemplate(compiler, functions, "typeRepr",     resolve_typeRepr, /*rtSafe=*/false, /*acceptsInlineArgs=*/true);

    // --- gc builtin: drain deferred-delete queue to reclaim dead objects ---
    registerOne(compiler, functions, "gc", compiler.voidType(), {}, builtin_gc, /*pure=*/false, /*rtSafe=*/false);

    // --- __gc_trace_cycle builtin: run one Phase 3 tracing cycle (shadow mode) ---
    // Returns Int (root count). Underscored to discourage normal-program use.
    registerOne(compiler, functions, "__gc_trace_cycle",  compiler.intType(), {}, builtin_gc_trace_cycle,  /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_trace_blacks", compiler.intType(), {}, builtin_gc_trace_blacks, /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_trace_whites", compiler.intType(), {}, builtin_gc_trace_whites, /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_drain_pool",   compiler.voidType(), {}, builtin_gc_drain_pool,   /*pure=*/false, /*rtSafe=*/false);

    // Phase 6 telemetry: step-budget verification.
    registerOne(compiler, functions, "__gc_step_count",       compiler.intType(), {}, builtin_gc_step_count,       /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_step_max_ns",      compiler.intType(), {}, builtin_gc_step_max_ns,      /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_step_sum_ns",      compiler.intType(), {}, builtin_gc_step_sum_ns,      /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_cycles_completed", compiler.intType(), {}, builtin_gc_cycles_completed, /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_reset_step_stats", compiler.intType(), {}, builtin_gc_reset_step_stats, /*pure=*/false, /*rtSafe=*/false);

    // Phase 6 driver-split telemetry. Argument is the GCStepSource enum
    // value (0 Safepoint, 1 NrtTick, 2 RtTick, 3 Sync).
    registerOne(compiler, functions, "__gc_step_count_by_source",  compiler.intType(), {compiler.intType()}, builtin_gc_step_count_by_source,  /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_step_max_ns_by_source", compiler.intType(), {compiler.intType()}, builtin_gc_step_max_ns_by_source, /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_step_sum_ns_by_source", compiler.intType(), {compiler.intType()}, builtin_gc_step_sum_ns_by_source, /*pure=*/false, /*rtSafe=*/false);

    // Per-VM step-budget knob.
    registerOne(compiler, functions, "__gc_get_step_budget_ns", compiler.intType(),  {},                       builtin_gc_get_step_budget_ns, /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_set_step_budget_ns", compiler.intType(),  {compiler.intType()},     builtin_gc_set_step_budget_ns, /*pure=*/false, /*rtSafe=*/false);

    // MMU (minimum mutator utilization) scheduler controls.
    registerOne(compiler, functions, "__gc_mmu_set_enabled",           compiler.intType(), {compiler.intType()},                    builtin_gc_mmu_set_enabled,           /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_mmu_set_target",            compiler.intType(), {compiler.intType(), compiler.intType()}, builtin_gc_mmu_set_target,            /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_mmu_enabled",               compiler.intType(), {},                                       builtin_gc_mmu_enabled,               /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_mmu_min_mutator_permille",  compiler.intType(), {},                                       builtin_gc_mmu_min_mutator_permille,  /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_mmu_escalations",           compiler.intType(), {},                                       builtin_gc_mmu_escalations,           /*pure=*/false, /*rtSafe=*/false);
    registerOne(compiler, functions, "__gc_mmu_reset",                 compiler.intType(), {},                                       builtin_gc_mmu_reset,                 /*pure=*/false, /*rtSafe=*/false);

    // Graph-traversal limit knobs (public, setListPrintLimit family).
    // Setters return the previous value.
    registerOne(compiler, functions, "getGraphMaxDepth",  compiler.intType(), {},                   builtin_get_graph_max_depth,  /*pure=*/false, /*rtSafe=*/true);
    registerOne(compiler, functions, "setGraphMaxDepth",  compiler.intType(), {compiler.intType()}, builtin_set_graph_max_depth,  /*pure=*/false, /*rtSafe=*/true);
    registerOne(compiler, functions, "getLazyForceLimit", compiler.intType(), {},                   builtin_get_lazy_force_limit, /*pure=*/false, /*rtSafe=*/true);
    registerOne(compiler, functions, "setLazyForceLimit", compiler.intType(), {compiler.intType()}, builtin_set_lazy_force_limit, /*pure=*/false, /*rtSafe=*/true);
    registerOne(compiler, functions, "getPrintMaxDepth",  compiler.intType(), {},                   builtin_get_print_max_depth,  /*pure=*/false, /*rtSafe=*/true);
    registerOne(compiler, functions, "setPrintMaxDepth",  compiler.intType(), {compiler.intType()}, builtin_set_print_max_depth,  /*pure=*/false, /*rtSafe=*/true);

    // --- Ref builtins ---
    // Phase 4g.6: ref / deref / setref read inline-composite args directly
    // out of the multi-word slot, eliminating the box-then-unbox round trip
    // that the old builtin calling convention required.
    registerTemplate(compiler, functions, "ref",          resolve_ref,       /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "deref",        resolve_deref,     /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "setref",       resolve_setref,    /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "setref",       resolve_setref_rev,/*rtSafe=*/true, /*acceptsInlineArgs=*/true);

    // --- Any builtins ---
    registerTemplate(compiler, functions, "any",          resolve_any_single,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "any",          resolve_any_variadic, /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
    registerTemplate(compiler, functions, "toAnyArray",   resolve_toAnyArray,   /*rtSafe=*/true, /*acceptsInlineArgs=*/true);
}

} // namespace ts

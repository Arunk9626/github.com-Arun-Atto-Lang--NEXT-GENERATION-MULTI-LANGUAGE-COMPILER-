#pragma once

#include <string>

namespace astra {

enum class TypeKind {
    Int,
    Float,
    Bool,
    String,
    Void,
    Struct,
    Unknown,
    Error
};

struct AstraType {
    TypeKind kind = TypeKind::Unknown;
    std::string name;

    static AstraType makeInt() { return {TypeKind::Int, "int"}; }
    static AstraType makeFloat() { return {TypeKind::Float, "float"}; }
    static AstraType makeBool() { return {TypeKind::Bool, "bool"}; }
    static AstraType makeString() { return {TypeKind::String, "string"}; }
    static AstraType makeVoid() { return {TypeKind::Void, "void"}; }
    static AstraType makeStruct(const std::string& structName) { return {TypeKind::Struct, structName}; }
    static AstraType makeUnknown() { return {TypeKind::Unknown, "unknown"}; }
    static AstraType makeError() { return {TypeKind::Error, "<error>"}; }

    bool operator==(const AstraType& other) const {
        if (kind != other.kind) return false;
        if (kind == TypeKind::Struct) return name == other.name;
        return true;
    }

    bool operator!=(const AstraType& other) const { return !(*this == other); }

    bool isNumeric() const { return kind == TypeKind::Int || kind == TypeKind::Float; }
    bool isError() const { return kind == TypeKind::Error; }

    std::string toString() const {
        if (!name.empty()) return name;
        switch (kind) {
            case TypeKind::Int: return "int";
            case TypeKind::Float: return "float";
            case TypeKind::Bool: return "bool";
            case TypeKind::String: return "string";
            case TypeKind::Void: return "void";
            case TypeKind::Struct: return name;
            case TypeKind::Unknown: return "unknown";
            case TypeKind::Error: return "<error>";
        }
        return "unknown";
    }
};

}  // namespace astra

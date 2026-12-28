#pragma once

#include <cstdint>
#include <limits>
#include <string>
#include <utility>

#include <angelscript.h>
#include <scriptarray/scriptarray.h>

#include "ce_common/tdf.hpp"
#include "ce_runtime/common/fs/ifile_stream.hpp"
#include "ce_runtime/common/fs/vfs.hpp"

namespace CE::Scripting::Bindings::TDF {
    inline CE::TDF::Bytes BytesFromArray(CScriptArray* value) {
        CE::TDF::Bytes bytes;
        if (!value) return bytes;

        bytes.resize(value->GetSize());
        for (asUINT i = 0; i < value->GetSize(); ++i)
            bytes[i] = *static_cast<const uint8_t*>(value->At(i));
        return bytes;
    }

    inline CScriptArray* MakeByteArray(const CE::TDF::Bytes& bytes) {
        if (bytes.size() > std::numeric_limits<asUINT>::max())
            throw CE::TDF::Error("TDF: byte array exceeds AngelScript array size limit");

        asIScriptContext* context = asGetActiveContext();
        if (!context)
            throw CE::TDF::Error("TDF: byte array conversion requires an active script context");

        asITypeInfo* type = context->GetEngine()->GetTypeInfoByDecl("array<uint8>");
        if (!type)
            throw CE::TDF::Error("TDF: AngelScript array<uint8> type is not registered");

        CScriptArray* result = CScriptArray::Create(type, static_cast<asUINT>(bytes.size()));
        for (asUINT i = 0; i < bytes.size(); ++i)
            *static_cast<uint8_t*>(result->At(i)) = bytes[i];
        return result;
    }

    inline bool TryGetBytes(const CE::TDF& value, CScriptArray*& result) {
        const auto* bytes = value.TryGet<CE::TDF::Bytes>();
        if (!bytes) return false;
        result = MakeByteArray(*bytes);
        return true;
    }

    inline CScriptArray* ValueBytes(
        const CE::TDF& value, const std::string& key, CScriptArray* fallback) {
        return MakeByteArray(value.Value<CE::TDF::Bytes>(key, BytesFromArray(fallback)));
    }

    inline CE::TDF MakeNull() { return {}; }
    inline CE::TDF MakeBool(bool value) { return value; }
    inline CE::TDF MakeInt(int32_t value) { return value; }
    inline CE::TDF MakeUInt(uint32_t value) { return value; }
    inline CE::TDF MakeInt64(int64_t value) { return value; }
    inline CE::TDF MakeUInt64(uint64_t value) { return value; }
    inline CE::TDF MakeFloat(float value) { return value; }
    inline CE::TDF MakeDouble(double value) { return value; }
    inline CE::TDF MakeString(const std::string& value) { return value; }
    inline CE::TDF MakeBytes(CScriptArray* value) { return BytesFromArray(value); }
    inline CE::TDF MakeObject() { return CE::TDF::MakeObject(); }
    inline CE::TDF MakeEmptyObject() { return MakeObject(); }
    inline CE::TDF MakeObject(CScriptArray* keys, CScriptArray* values) {
        if (!keys || !values || keys->GetSize() != values->GetSize())
            throw CE::TDF::Error("TDF: MakeObject requires matching key and value arrays");

        CE::TDF result = CE::TDF::MakeObject();
        for (asUINT i = 0; i < keys->GetSize(); ++i) {
            const auto& key = *static_cast<const std::string*>(keys->At(i));
            const auto& value = *static_cast<const CE::TDF*>(values->At(i));
            result.Get<CE::TDF::Object>().emplace(key, value);
        }
        return result;
    }
    inline CE::TDF MakeArray() { return CE::TDF::MakeArray(); }
    inline CE::TDF MakeEmptyArray() { return MakeArray(); }
    inline CE::TDF MakeArray(CScriptArray* values) {
        CE::TDF result = CE::TDF::MakeArray();
        if (values) {
            for (asUINT i = 0; i < values->GetSize(); ++i)
                result.Get<CE::TDF::Array>().push_back(*static_cast<const CE::TDF*>(values->At(i)));
        }
        return result;
    }

    inline bool ReadBool(const CE::TDF& value) { return value.TryGet<bool>() ? value.Get<bool>() : false; }
    inline int32_t ReadInt(const CE::TDF& value) { return value.TryGet<int32_t>() ? value.Get<int32_t>() : 0; }
    inline uint32_t ReadUInt(const CE::TDF& value) { return value.TryGet<uint32_t>() ? value.Get<uint32_t>() : 0; }
    inline int64_t ReadInt64(const CE::TDF& value) { return value.TryGet<int64_t>() ? value.Get<int64_t>() : 0; }
    inline uint64_t ReadUInt64(const CE::TDF& value) { return value.TryGet<uint64_t>() ? value.Get<uint64_t>() : 0; }
    inline float ReadFloat(const CE::TDF& value) { return value.TryGet<float>() ? value.Get<float>() : 0.0f; }
    inline double ReadDouble(const CE::TDF& value) { return value.TryGet<double>() ? value.Get<double>() : 0.0; }
    inline std::string ReadString(const CE::TDF& value) {
        return value.TryGet<std::string>() ? value.Get<std::string>() : std::string{};
    }
    inline CScriptArray* ReadBytes(const CE::TDF& value) {
        return MakeByteArray(value.TryGet<CE::TDF::Bytes>() ? value.Get<CE::TDF::Bytes>() : CE::TDF::Bytes{});
    }
    inline CE::TDF FromBytes(CScriptArray* bytes, uint64_t max_depth = CE::TDF::kDefaultMaxDepth) {
        return CE::TDF::FromBytes(BytesFromArray(bytes), static_cast<size_t>(max_depth));
    }

    inline CE::TDF Find(const CE::TDF& value, const std::string& key) {
        const CE::TDF* child = value.Find(key);
        return child ? *child : CE::TDF{};
    }
    inline CE::TDF FindPath(const CE::TDF& value, const std::string& path, int separator = '/') {
        const CE::TDF* child = value.FindPath(path, static_cast<char>(separator));
        return child ? *child : CE::TDF{};
    }
    inline CScriptArray* ToBytes(const CE::TDF& value) { return MakeByteArray(value.ToBytes()); }

    inline bool TryGet(const CE::TDF& value, bool& result) {
        const bool* item = value.TryGet<bool>();
        if (!item) return false;
        result = *item;
        return true;
    }
    inline bool TryGet(const CE::TDF& value, int32_t& result) {
        const int32_t* item = value.TryGet<int32_t>();
        if (!item) return false;
        result = *item;
        return true;
    }
    inline bool TryGet(const CE::TDF& value, uint32_t& result) {
        const uint32_t* item = value.TryGet<uint32_t>();
        if (!item) return false;
        result = *item;
        return true;
    }
    inline bool TryGet(const CE::TDF& value, int64_t& result) {
        const int64_t* item = value.TryGet<int64_t>();
        if (!item) return false;
        result = *item;
        return true;
    }
    inline bool TryGet(const CE::TDF& value, uint64_t& result) {
        const uint64_t* item = value.TryGet<uint64_t>();
        if (!item) return false;
        result = *item;
        return true;
    }
    inline bool TryGet(const CE::TDF& value, float& result) {
        const float* item = value.TryGet<float>();
        if (!item) return false;
        result = *item;
        return true;
    }
    inline bool TryGet(const CE::TDF& value, double& result) {
        const double* item = value.TryGet<double>();
        if (!item) return false;
        result = *item;
        return true;
    }
    inline bool TryGet(const CE::TDF& value, std::string& result) {
        const std::string* item = value.TryGet<std::string>();
        if (!item) return false;
        result = *item;
        return true;
    }

    inline bool IsBool(const CE::TDF& value) { return value.TryGet<bool>() != nullptr; }

    inline CE::TDF Get(const CE::TDF& value, const std::string& key) {
        const CE::TDF* child = value.Find(key);
        return child ? *child : CE::TDF{};
    }
    inline void Set(CE::TDF& value, const std::string& key, CE::TDF child) { value[key] = std::move(child); }
    inline bool Has(const CE::TDF& value, const std::string& key) { return value.Contains(key); }
    inline bool Remove(CE::TDF& value, const std::string& key) { return value.Erase(key); }

    inline bool Save(Common::FS::VFS::VFS& vfs, const CE::TDF& value, const std::string& path) {
        try {
            auto file = vfs.OpenFile(path, Common::FS::VFS::OpenFlags::Write | Common::FS::VFS::OpenFlags::Create);
            if (!file) return false;
            Common::FS::VFS::OStream stream(std::move(file));
            value.Write(stream);
            stream.flush();
            return stream.good();
        } catch (...) { return false; }
    }

    inline bool Load(Common::FS::VFS::VFS& vfs, CE::TDF& value, const std::string& path) {
        try {
            auto file = vfs.OpenFile(path);
            if (!file) return false;
            Common::FS::VFS::IStream stream(std::move(file));
            value = CE::TDF::Read(stream);
            return true;
        } catch (...) { return false; }
    }
} // namespace CE::Scripting::Bindings::TDF

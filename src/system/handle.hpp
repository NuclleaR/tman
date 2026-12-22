#pragma once

#include <3ds.h>

#include <memory>
#include <utility>

namespace tman::sys {

// Owns one system resource and closes it on destruction.
template <typename Traits>
class UniqueResource {
public:
    using Value = typename Traits::Value;

    UniqueResource() = default;
    explicit UniqueResource(Value value) : value_(value) {}
    ~UniqueResource() { reset(); }

    UniqueResource(const UniqueResource&) = delete;
    UniqueResource& operator=(const UniqueResource&) = delete;

    UniqueResource(UniqueResource&& other) noexcept : value_(other.release()) {}
    UniqueResource& operator=(UniqueResource&& other) noexcept {
        if (this != &other) {
            reset();
            value_ = other.release();
        }
        return *this;
    }

    Value get() const { return value_; }
    explicit operator bool() const { return value_ != Value{}; }

    // For system calls that return the resource through a pointer.
    Value* out() {
        reset();
        return &value_;
    }

    Value release() { return std::exchange(value_, Value{}); }

    void reset() {
        if (value_ != Value{}) {
            Traits::close(value_);
            value_ = Value{};
        }
    }

private:
    Value value_{};
};

struct KernelTraits {
    using Value = Handle;
    static void close(Handle handle) { svcCloseHandle(handle); }
};

struct FileTraits {
    using Value = Handle;
    static void close(Handle handle) { FSFILE_Close(handle); }
};

struct DirectoryTraits {
    using Value = Handle;
    static void close(Handle handle) { FSDIR_Close(handle); }
};

struct ArchiveTraits {
    using Value = FS_Archive;
    static void close(FS_Archive archive) { FSUSER_CloseArchive(archive); }
};

using KernelHandle = UniqueResource<KernelTraits>;
using File = UniqueResource<FileTraits>;
using Directory = UniqueResource<DirectoryTraits>;
using Archive = UniqueResource<ArchiveTraits>;

struct LinearDeleter {
    void operator()(void* memory) const { linearFree(memory); }
};

template <typename T>
using LinearPtr = std::unique_ptr<T, LinearDeleter>;

// Scoped lock for LightLock.
class LockGuard {
public:
    explicit LockGuard(LightLock& lock) : lock_(lock) { LightLock_Lock(&lock_); }
    ~LockGuard() { LightLock_Unlock(&lock_); }

    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;

private:
    LightLock& lock_;
};

}  // namespace tman::sys

#include "vm/code/string.hpp"

#include <cstring>

namespace fluir {
  String::String(const String& other) :
    data_(other.data_ ? std::make_unique_for_overwrite<std::byte[]>(other.dataSize()) : nullptr) {
    std::memcpy(data_.get(), other.data_.get(), other.dataSize());
  }

  String::String(size_t len) : data_(std::make_unique_for_overwrite<std::byte[]>(len + HEADER_SIZE)) {
    headerPtr()->size = len;
  }

  String& String::operator=(const String& other) {
    if (this == &other) {
      return *this;
    }
    if (!other.data_) {
      data_.reset();
      return *this;
    }

    data_ = std::make_unique_for_overwrite<std::byte[]>(other.dataSize());
    std::memcpy(data_.get(), other.data_.get(), other.dataSize());
    return *this;
  }

  String createStaticString(const std::string_view in) {
    String out;
    out.data_ = std::make_unique_for_overwrite<std::byte[]>(in.size() + String::HEADER_SIZE);
    out.headerPtr()->size = in.size();
    std::memcpy(out.charsPtr(), in.data(), in.size());
    return out;
  }
}  // namespace fluir

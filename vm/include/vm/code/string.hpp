#ifndef FLUIR_VM_CODE_STRING_HPP
#define FLUIR_VM_CODE_STRING_HPP

#include <cstring>
#include <memory>
#include <string_view>

namespace fluir {
  class String {
   public:
    String() = default;
    explicit String(size_t len);
    String(const String&);
    String& operator=(const String&);
    String(String&&) = default;
    String& operator=(String&&) = default;
    ~String() = default;

    /** Returns the number of bytes in the String */
    [[nodiscard]] size_t size() const { return data_ ? headerPtr()->size : 0; }
    [[nodiscard]] char* chars() { return charsPtr(); }
    [[nodiscard]] char const* chars() const { return charsPtr(); }
    /** Returns a string view of this String */
    [[nodiscard]] std::string_view view() const { return std::string_view{charsPtr(), size()}; }

    friend bool operator==(const String& lhs, const String& rhs) {
      if (lhs.size() == 0 && rhs.size() == 0) {
        return true;
      }
      return std::memcmp(lhs.data_.get(), rhs.data_.get(), lhs.size() + HEADER_SIZE) == 0;
    }

    friend String createStaticString(const std::string_view in);

   private:
    struct Header {
      size_t size;
    };
    static constexpr size_t HEADER_SIZE = sizeof(Header);

    std::unique_ptr<std::byte[]> data_{nullptr}; /**< The buffer into the data */

    [[nodiscard]] Header* headerPtr() const { return std::launder(reinterpret_cast<Header*>(data_.get())); }
    [[nodiscard]] char* charsPtr() const { return std::launder(reinterpret_cast<char*>(data_.get() + HEADER_SIZE)); }
    [[nodiscard]] size_t dataSize() const { return data_ ? headerPtr()->size + HEADER_SIZE : 0; }
  };

  String createStaticString(const std::string_view in);
}  // namespace fluir

#endif

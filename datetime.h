#pragma once

// Minimal std::chrono-backed date/time types for the kdb table library.
//
//   kdb::Timestamp : nanoseconds since the unix epoch, a bare 8-byte int64
//                    wrapper. It doubles as the ON-DISK storage type for kdb
//                    'p' (timestamp) columns, so it must stay trivially
//                    copyable and exactly 8 bytes (it is reinterpret_cast'd
//                    straight out of the memory mapping).
//   kdb::Date      : a calendar day, backed by std::chrono::sys_days.

#include <chrono>
#include <compare>
#include <cstdint>
#include <cstdio>
#include <ostream>
#include <string>

namespace kdb {

enum class DateFormat { Short, Long, Dot };

class Timestamp {
 public:
  constexpr Timestamp() = default;
  explicit constexpr Timestamp(int64_t nanosSinceEpoch) : nanos_(nanosSinceEpoch) {}
  constexpr Timestamp(int64_t sec, int32_t nsec)
      : nanos_(sec * kNanosPerSecond + nsec) {}

  constexpr int64_t toNSecs() const { return nanos_; }
  constexpr int64_t sec() const { return nanos_ / kNanosPerSecond; }
  constexpr int64_t nsec() const { return nanos_ % kNanosPerSecond; }
  constexpr bool empty() const { return nanos_ == 0; }

  constexpr Timestamp operator+(Timestamp o) const { return Timestamp(nanos_ + o.nanos_); }
  constexpr Timestamp operator-(Timestamp o) const { return Timestamp(nanos_ - o.nanos_); }
  constexpr Timestamp& operator+=(Timestamp o) { nanos_ += o.nanos_; return *this; }
  constexpr Timestamp& operator-=(Timestamp o) { nanos_ -= o.nanos_; return *this; }

  constexpr bool operator==(const Timestamp&) const = default;
  constexpr auto operator<=>(const Timestamp&) const = default;

 private:
  static constexpr int64_t kNanosPerSecond = 1'000'000'000LL;
  int64_t nanos_ = 0;
};

static_assert(sizeof(Timestamp) == 8, "kdb::Timestamp must stay an 8-byte int64 (it is the on-disk 'p' storage type)");

inline std::ostream& operator<<(std::ostream& os, Timestamp ts) {
  return os << ts.toNSecs();
}

class Date {
 public:
  Date() = default;

  Date(int year, unsigned month, unsigned day) {
    set(year, month, day);
  }

  // Parse a date string. Short = "YYYYMMDD" (no separators — the splay-date
  // discovery code strips the dots before calling with Short); Dot/Long accept
  // the corresponding separators.
  Date(const char* s, DateFormat fmt) {
    int y = 0, m = 0, d = 0;
    switch (fmt) {
      case DateFormat::Short: std::sscanf(s, "%4d%2d%2d", &y, &m, &d); break;
      case DateFormat::Dot:   std::sscanf(s, "%d.%d.%d", &y, &m, &d); break;
      case DateFormat::Long:  std::sscanf(s, "%d-%d-%d", &y, &m, &d); break;
    }
    set(y, static_cast<unsigned>(m), static_cast<unsigned>(d));
  }

  // ns-since-epoch timestamp -> calendar day (UTC).
  explicit Date(Timestamp ts)
      : days_(std::chrono::floor<std::chrono::days>(
            std::chrono::sys_time<std::chrono::nanoseconds>(
                std::chrono::nanoseconds(ts.toNSecs())))) {}

  int daysSinceEpoch() const { return days_.time_since_epoch().count(); }

  std::string toString(DateFormat fmt) const {
    const std::chrono::year_month_day ymd{days_};
    const int y = static_cast<int>(ymd.year());
    const unsigned m = static_cast<unsigned>(ymd.month());
    const unsigned d = static_cast<unsigned>(ymd.day());
    char buf[16];
    switch (fmt) {
      case DateFormat::Short: std::snprintf(buf, sizeof(buf), "%04d%02u%02u", y, m, d); break;
      case DateFormat::Long:  std::snprintf(buf, sizeof(buf), "%04d-%02u-%02u", y, m, d); break;
      case DateFormat::Dot:   std::snprintf(buf, sizeof(buf), "%04d.%02u.%02u", y, m, d); break;
    }
    return buf;
  }

  bool operator==(const Date&) const = default;
  auto operator<=>(const Date&) const = default;

 private:
  void set(int year, unsigned month, unsigned day) {
    const std::chrono::year_month_day ymd{
        std::chrono::year{year}, std::chrono::month{month}, std::chrono::day{day}};
    // Invalid / unparsed dates collapse to the epoch (daysSinceEpoch()==0), which
    // the splay-date discovery rejects with its `> 0` guard.
    days_ = ymd.ok() ? std::chrono::sys_days{ymd} : std::chrono::sys_days{};
  }

  std::chrono::sys_days days_{};
};

}  // namespace kdb

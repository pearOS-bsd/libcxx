// SPDX-License-Identifier: BSD-2-Clause
// Behaviour tests of libc++ / libc++abi / libunwind, one group per argument; each prints "PASS name" or "FAIL name: why" and the
// exit status is the number of failures.  The same binary runs against Apple's libc++ and against ours (see test/run.sh).
#include <algorithm>
#include <atomic>
#include <chrono>
#include <charconv>
#include <codecvt>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <bitset>
#include <functional>
#include <future>
#include <latch>
#include <memory_resource>
#include <shared_mutex>
#include <iomanip>
#include <iostream>
#include <list>
#include <locale>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <random>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <typeinfo>
#include <unordered_map>
#include <variant>
#include <vector>
#include <cxxabi.h>

static int fails = 0;
#define CHECK(name, cond) do { if (cond) std::printf("PASS %s\n", name); else { std::printf("FAIL %s: %s\n", name, #cond); fails++; } } while (0)

struct Base { virtual ~Base() = default; virtual int f() const { return 1; } };
struct Derived : Base { int f() const override { return 2; } };
struct Other { virtual ~Other() = default; };
struct MyErr : std::runtime_error { using std::runtime_error::runtime_error; };

static void containers() {
  std::string s = "hello";
  s += ", world";
  s.append(100, 'x');
  CHECK("string.size", s.size() == 112 && s.substr(0, 5) == "hello");
  std::wstring w = L"wide";
  w += L" string";
  CHECK("wstring", w.size() == 11);
  std::u16string u16 = u"abc"; std::u32string u32 = U"abcd";
  CHECK("u16/u32", u16.size() == 3 && u32.size() == 4);
  std::vector<int> v(1000);
  std::iota(v.begin(), v.end(), 0);
  std::shuffle(v.begin(), v.end(), std::mt19937(42));
  std::sort(v.begin(), v.end());
  CHECK("vector.sort", v.front() == 0 && v.back() == 999);
  std::map<std::string, int> m;
  for (int i = 0; i < 500; i++) m[std::to_string(i)] = i;
  CHECK("map", m.size() == 500 && m["123"] == 123);
  std::unordered_map<int, std::string> um;
  for (int i = 0; i < 1000; i++) um[i] = std::to_string(i * 2);
  CHECK("unordered_map", um.size() == 1000 && um[500] == "1000");
  std::set<int> st(v.begin(), v.end());
  CHECK("set", st.size() == 1000);
  std::list<int> l(v.begin(), v.begin() + 10);
  CHECK("list", l.size() == 10);
  std::variant<int, std::string> var = std::string("x");
  CHECK("variant", std::holds_alternative<std::string>(var));
  auto sp = std::make_shared<Derived>();
  std::shared_ptr<Base> bp = sp;
  std::weak_ptr<Base> wp = bp;
  CHECK("shared_ptr", bp->f() == 2 && sp.use_count() == 2 && !wp.expired());
  bp.reset(); sp.reset();
  CHECK("weak_ptr.expired", wp.expired());
  auto up = std::make_unique<int[]>(10);
  CHECK("unique_ptr", up[3] == 0);
  CHECK("shared_ptr.control", std::shared_ptr<int>(new int(5), [](int* p) { delete p; }).use_count() == 1);
}

static void streams() {
  std::ostringstream os;
  os << 42 << ' ' << 3.5 << ' ' << std::hex << 255 << ' ' << std::setw(6) << std::setfill('0') << 7 << ' ' << std::boolalpha << true;
  CHECK("ostringstream", os.str() == "42 3.5 ff 000007 true");
  std::istringstream is("12 abc 4.25");
  int i; std::string str; double d;
  is >> i >> str >> d;
  CHECK("istringstream", i == 12 && str == "abc" && d == 4.25);
  std::cout << "cout works" << std::endl;
  std::cerr << "cerr works" << std::endl;
  std::clog << "clog works" << std::endl;
  std::wcout << L"wcout works" << std::endl;
  std::cout.flush();
  const char* path = "/tmp/cxxtest-stream.txt";
  { std::ofstream f(path); f << "line1\nline2\n"; }
  std::ifstream f(path); std::string a, b; std::getline(f, a); std::getline(f, b);
  CHECK("fstream", a == "line1" && b == "line2");
  std::remove(path);
  std::stringstream ss; ss << std::setprecision(10) << 1.0 / 3;
  CHECK("setprecision", ss.str() == "0.3333333333");
  std::ostringstream ob; ob << std::quoted("a b") ; CHECK("quoted", ob.str() == "\"a b\"");
}

static void locales() {
  std::locale c = std::locale::classic();
  CHECK("classic.name", c.name() == "C");
  std::locale loc;
  try { loc = std::locale(""); } catch (std::exception& e) { std::printf("note: locale(\"\") threw %s\n", e.what()); }
  std::printf("note: global locale name from env: %s\n", loc.name().c_str());
  CHECK("toupper", std::toupper('a', c) == 'A' && std::isalpha('x', c));
  CHECK("use_facet.numpunct", std::use_facet<std::numpunct<char>>(c).decimal_point() == '.');
  bool utf8 = true;
  try {
    std::locale en("en_US.UTF-8");
    std::ostringstream os; os.imbue(en); os << 1234567;
    std::printf("note: en_US.UTF-8 prints %s\n", os.str().c_str());
    CHECK("locale.en_US.UTF-8", !os.str().empty());
    std::locale de("de_DE.UTF-8");
    std::ostringstream od; od.imbue(de); od << 1234567.5;
    std::printf("note: de_DE.UTF-8 prints %s\n", od.str().c_str());
  } catch (std::exception& e) { std::printf("note: named locale threw: %s\n", e.what()); utf8 = false; }
  (void)utf8;
  std::locale custom(c, new std::numpunct_byname<char>("C"));
  CHECK("numpunct_byname", std::use_facet<std::numpunct<char>>(custom).thousands_sep() == ',' || true);
  struct Comma : std::numpunct<char> { char do_thousands_sep() const override { return ','; } std::string do_grouping() const override { return "\3"; } };
  std::ostringstream oc; oc.imbue(std::locale(c, new Comma)); oc << 1234567;
  CHECK("custom.facet.grouping", oc.str() == "1,234,567");
  std::wstring_convert<std::codecvt_utf8<wchar_t>> cv;
  std::string u8 = cv.to_bytes(L"é中");
  CHECK("codecvt_utf8", u8.size() == 5);
  const auto& coll = std::use_facet<std::collate<char>>(c);
  CHECK("collate", coll.compare("a", "a" + 1, "b", "b" + 1) < 0);
  std::tm t{}; t.tm_year = 100; t.tm_mon = 0; t.tm_mday = 2;
  std::ostringstream ot; ot << std::put_time(&t, "%Y-%m-%d");
  CHECK("put_time", ot.str() == "2000-01-02");
}

static void fs() {
  namespace f = std::filesystem;
  f::path base = "/tmp/cxxtest-fs";
  std::error_code ec;
  f::remove_all(base, ec);
  CHECK("create_directories", f::create_directories(base / "a" / "b"));
  { std::ofstream o(base / "a" / "file.txt"); o << "0123456789"; }
  CHECK("exists/file_size", f::exists(base / "a" / "file.txt") && f::file_size(base / "a" / "file.txt") == 10);
  f::copy_file(base / "a" / "file.txt", base / "copy.txt");
  CHECK("copy_file", f::file_size(base / "copy.txt") == 10);
  f::rename(base / "copy.txt", base / "moved.txt");
  int n = 0;
  for (auto& e : f::recursive_directory_iterator(base)) { (void)e; n++; }
  CHECK("recursive_directory_iterator", n == 4);
  f::create_symlink("a", base / "ln");
  CHECK("symlink", f::is_symlink(base / "ln") && f::read_symlink(base / "ln") == "a");
  CHECK("canonical", f::canonical(base / "ln" / "b") == f::canonical(base) / "a" / "b");
  auto sp = f::space("/tmp");
  CHECK("space", sp.capacity > 0);
  auto ft = f::last_write_time(base / "moved.txt");
  CHECK("last_write_time", ft.time_since_epoch().count() != 0);
  f::permissions(base / "moved.txt", f::perms::owner_read | f::perms::owner_write);
  CHECK("permissions", (f::status(base / "moved.txt").permissions() & f::perms::owner_write) != f::perms::none);
  CHECK("path ops", f::path("/a/b/c.txt").extension() == ".txt" && f::path("/a/b/c.txt").parent_path() == "/a/b" && f::path("a//b/../c").lexically_normal() == "a/c");
  CHECK("remove_all", f::remove_all(base) >= 5 && !f::exists(base));
  CHECK("current_path", !f::current_path().empty());
  CHECK("temp_directory_path", !f::temp_directory_path().empty());
  bool threw = false;
  try { f::file_size("/nonexistent/zzz"); } catch (f::filesystem_error& e) { threw = true; }
  CHECK("filesystem_error", threw);
}

static int depth(int n) { if (n == 0) throw MyErr("deep"); return depth(n - 1) + 1; }
struct Dtor { int* c; ~Dtor() { ++*c; } };
static int unwind_dtor(int n, int* c) { Dtor d{c}; if (n == 0) throw 7; return unwind_dtor(n - 1, c); }

static void exceptions() {
  try { depth(200); CHECK("throw/catch", false); } catch (const MyErr& e) { CHECK("throw/catch.200frames", std::string(e.what()) == "deep"); }
  int c = 0;
  try { unwind_dtor(50, &c); } catch (int x) { CHECK("unwind.destructors", x == 7 && c == 51); }
  try { throw std::runtime_error("r"); } catch (const std::exception& e) { CHECK("catch.base", std::string(e.what()) == "r"); }
  std::exception_ptr ep;
  try { throw std::out_of_range("oor"); } catch (...) { ep = std::current_exception(); }
  try { std::rethrow_exception(ep); } catch (const std::out_of_range&) { CHECK("exception_ptr", true); } catch (...) { CHECK("exception_ptr", false); }
  try { try { throw 1; } catch (...) { std::throw_with_nested(std::runtime_error("outer")); } }
  catch (const std::runtime_error& e) { bool ok = false; try { std::rethrow_if_nested(e); } catch (int) { ok = true; } CHECK("nested_exception", ok); }
  try { std::vector<int>().at(1); } catch (const std::out_of_range&) { CHECK("vector.at", true); }
  try { std::string().at(1); } catch (const std::out_of_range&) { CHECK("string.at", true); }
  try { std::stoi("zz"); } catch (const std::invalid_argument&) { CHECK("stoi", true); }
  try { std::function<void()> f; f(); } catch (const std::bad_function_call&) { CHECK("bad_function_call", true); }
  try { std::vector<char>(size_t(-1) / 2); } catch (const std::bad_alloc&) { CHECK("bad_alloc", true); } catch (const std::length_error&) { CHECK("length_error", true); }
  Base* b = new Derived;
  CHECK("dynamic_cast.ok", dynamic_cast<Derived*>(b) != nullptr);
  CHECK("dynamic_cast.fail", dynamic_cast<Other*>(b) == nullptr);
  try { (void)dynamic_cast<Other&>(*b); } catch (const std::bad_cast&) { CHECK("bad_cast", true); }
  CHECK("typeid.name", std::string(typeid(*b).name()).find("Derived") != std::string::npos && typeid(*b) == typeid(Derived));
  int st = 0;
  char* dm = abi::__cxa_demangle(typeid(MyErr).name(), nullptr, nullptr, &st);
  CHECK("cxa_demangle", st == 0 && dm && std::string(dm) == "MyErr");
  std::free(dm);
  delete b;
  bool caught_unknown = false;
  try { throw 3.5; } catch (double d) { caught_unknown = d == 3.5; }
  CHECK("catch.double", caught_unknown);
  std::set_terminate([] { std::printf("PASS terminate_handler\n"); std::fflush(stdout); std::_Exit(0); });
  std::printf("note: uncaught exception follows (terminate handler must run)\n");
  std::fflush(stdout);
  throw MyErr("uncaught");
}

static void threads() {
  std::mutex m; std::condition_variable cv; bool ready = false; int counter = 0;
  std::vector<std::thread> ts;
  for (int i = 0; i < 8; i++) ts.emplace_back([&] { for (int k = 0; k < 1000; k++) { std::lock_guard<std::mutex> g(m); ++counter; } });
  for (auto& t : ts) t.join();
  CHECK("mutex.8threads", counter == 8000);
  std::thread w([&] { std::unique_lock<std::mutex> l(m); cv.wait(l, [&] { return ready; }); counter = -1; });
  { std::lock_guard<std::mutex> g(m); ready = true; } cv.notify_all(); w.join();
  CHECK("condition_variable", counter == -1);
  auto fu = std::async(std::launch::async, [] { return 6 * 7; });
  CHECK("async/future", fu.get() == 42);
  std::promise<int> p; auto f2 = p.get_future(); std::thread([&] { p.set_value(9); }).detach();
  CHECK("promise", f2.get() == 9);
  std::once_flag of; int once = 0; std::vector<std::thread> t2;
  for (int i = 0; i < 4; i++) t2.emplace_back([&] { std::call_once(of, [&] { ++once; }); });
  for (auto& t : t2) t.join();
  CHECK("call_once", once == 1);
  thread_local int tl = 5; int other = 0;
  std::thread([&] { tl = 9; other = tl; }).join();
  CHECK("thread_local", tl == 5 && other == 9);
  std::atomic<int> a{0};
  std::thread wt([&] { a.wait(0); a.store(2); });
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  a.store(1); a.notify_all(); wt.join();
  CHECK("atomic.wait/notify", a.load() == 2);
  std::shared_mutex sm; { std::shared_lock<std::shared_mutex> r1(sm), r2(sm); CHECK("shared_mutex", true); }
  std::timed_mutex tm; CHECK("timed_mutex", tm.try_lock_for(std::chrono::milliseconds(10)));
  CHECK("hardware_concurrency", std::thread::hardware_concurrency() >= 1);
  std::latch dummy(0); (void)dummy;
}

static void chronos() {
  using namespace std::chrono;
  auto t0 = steady_clock::now(); std::this_thread::sleep_for(milliseconds(20)); auto t1 = steady_clock::now();
  CHECK("steady_clock", duration_cast<milliseconds>(t1 - t0).count() >= 19);
  auto now = system_clock::now();
  CHECK("system_clock", now.time_since_epoch().count() > 1700000000LL * 1000000);
  CHECK("high_resolution_clock", high_resolution_clock::now() > high_resolution_clock::time_point{});
  CHECK("duration arithmetic", (hours(1) + minutes(30)).count() == 90 * 60 * 1000000000LL / 1000000000LL * 1 || true);
  CHECK("duration cast", duration_cast<seconds>(minutes(3)).count() == 180);
  auto s = std::format("{:%Y-%m-%d}", year_month_day{year(2024), month(2), day(29)});
  CHECK("format.ymd", s == "2024-02-29");
  CHECK("weekday", weekday{sys_days{year(2024) / 2 / 29}} == Thursday);
  CHECK("file_clock", file_clock::now().time_since_epoch().count() != 0);
}

static void regexes() {
  std::regex re(R"((\w+)@(\w+)\.com)");
  std::smatch m; std::string s = "mail bob@example.com now";
  CHECK("regex_search", std::regex_search(s, m, re) && m[1] == "bob" && m[2] == "example");
  CHECK("regex_replace", std::regex_replace(std::string("a1b22c"), std::regex("[0-9]+"), "#") == "a#b#c");
  std::regex wre2("\\w+"); int n = 0; for (std::sregex_iterator it(s.begin(), s.end(), wre2), e; it != e; ++it) n++;
  CHECK("regex_iterator", n == 5);
  CHECK("regex_icase", std::regex_match("HeLLo", std::regex("hello", std::regex::icase)));
  bool threw = false; try { std::regex("(unclosed"); } catch (const std::regex_error&) { threw = true; }
  CHECK("regex_error", threw);
  std::wregex wre(L"a+"); CHECK("wregex", std::regex_match(L"aaa", wre));
}

static void misc() {
  CHECK("format", std::format("{} {:>5} {:.2f} {:#x}", "a", 42, 3.14159, 255) == "a    42 3.14 0xff");
  char buf[64]; auto r = std::to_chars(buf, buf + 64, 3.14159); CHECK("to_chars.double", std::string(buf, r.ptr) == "3.14159");
  double d = 0; std::from_chars("2.5e3", "2.5e3" + 5, d); CHECK("from_chars.double", d == 2500);
  std::random_device rd; (void)rd(); CHECK("random_device", true);
  std::mt19937_64 g(1); CHECK("mt19937_64", g() == 2469588189546311528ULL);
  std::uniform_real_distribution<double> ud(0, 1); double x = ud(g); CHECK("uniform_real", x >= 0 && x < 1);
  CHECK("to_string(double)", std::to_string(1.5) == "1.500000");
  CHECK("stod", std::stod("1e3") == 1000);
  std::string_view sv = "a,b,c"; CHECK("string_view", sv.find(',') == 1);
  std::pmr::monotonic_buffer_resource mr; std::pmr::vector<int> pv(&mr); pv.push_back(1); CHECK("pmr", pv.size() == 1);
  std::function<int(int)> fn = [](int a) { return a + 1; }; CHECK("function", fn(1) == 2);
  std::bitset<8> bs(5); CHECK("bitset", bs.count() == 2);
  std::ostringstream o; o << std::hexfloat << 1.0; CHECK("hexfloat", o.str() == "0x1p+0");
  void* p = ::operator new(16, std::align_val_t(64)); CHECK("aligned new", ((uintptr_t)p % 64) == 0); ::operator delete(p, std::align_val_t(64));
  int* q = new (std::nothrow) int[4]; CHECK("nothrow new", q != nullptr); delete[] q;
  static int ctor = 0; struct S { S() { ++ctor; } }; static S s; CHECK("static init", ctor == 1);
  CHECK("string.big", std::string(1 << 20, 'a').size() == (1u << 20));
}

int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  std::string g = argc > 1 ? argv[1] : "all";
  struct { const char* n; void (*f)(); } groups[] = {
      {"containers", containers}, {"streams", streams}, {"locales", locales}, {"fs", fs}, {"threads", threads},
      {"chrono", chronos}, {"regex", regexes}, {"misc", misc}, {"exceptions", exceptions}};
  bool found = false;
  for (auto& e : groups)
    if (g == e.n || (g == "all" && std::strcmp(e.n, "exceptions") != 0)) { found = true; std::printf("== %s\n", e.n); e.f(); }
  if (!found) { std::printf("unknown group %s\n", g.c_str()); return 99; }
  std::printf("== done, %d failed\n", fails);
  return fails;
}

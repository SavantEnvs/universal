// Fuzzes the per-type text parsers (parse(string, T&) and the string-based construction path)
// for the main number families; on success, prints the value and does a round trip through double.
#include <cstdint>
#include <cstddef>
#include <string>
#include <sstream>
#include <exception>
#include <universal/number/posit/posit.hpp>
#include <universal/number/cfloat/cfloat.hpp>
#include <universal/number/fixpnt/fixpnt.hpp>
#include <universal/number/bfloat16/bfloat16.hpp>
#include <universal/number/dd/dd.hpp>
#include <universal/number/qd/qd.hpp>
#include <universal/number/dd_cascade/dd_cascade.hpp>
#include <universal/number/td_cascade/td_cascade.hpp>
#include <universal/number/qd_cascade/qd_cascade.hpp>
#include <universal/number/dfloat/dfloat.hpp>
#include <universal/number/hfloat/hfloat.hpp>
#include <universal/number/rational/rational.hpp>
#include <universal/number/efloat/efloat.hpp>
#include <universal/number/erational/erational.hpp>
#include <universal/number/unum/unum.hpp>
#include <universal/number/einteger/einteger.hpp>
#include <universal/number/edecimal/edecimal.hpp>

using namespace sw::universal;

template<typename T>
static void run(const std::string& s) {
	T v{};
	if (!parse(s, v)) return;
	std::ostringstream o;
	o << v << double(v);
	T w = static_cast<T>(double(v));
	o << (w + v) << (w * v);
}

// The extended-precision types: efloat/unum/einteger have a free parse(); erational/edecimal
// parse through a member function. Success is followed by printing and arithmetic.
template<typename T, typename P>
static void run_ext(const std::string& s, P parser) {
	T v{};
	if (!parser(s, v)) return;
	std::ostringstream o;
	o << v << double(v);
	o << (v + v) << (v * v);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size < 2) return -1;
	unsigned sel = data[0] % 20;
	std::string s(reinterpret_cast<const char*>(data + 1), size - 1);
	try {
		switch (sel) {
		case 0: run<posit<32, 2>>(s); break;
		case 1: run<posit<16, 1>>(s); break;
		case 2: run<cfloat<16, 5, uint16_t, true, false, false>>(s); break;
		case 3: run<cfloat<32, 8, uint32_t, true, false, false>>(s); break;
		case 4: run<fixpnt<16, 8, Modulo, uint16_t>>(s); break;
		case 5: run<dd>(s); break;
		case 6: run<qd>(s); break;
		case 7: run<dd_cascade>(s); break;
		case 8: run<td_cascade>(s); break;
		case 9: run<qd_cascade>(s); break;
		case 10: run<dfloat<16, 8>>(s); break;
		case 11: run<hfloat<14, 7>>(s); break;
		case 12: run<bfloat16>(s); break;
		case 13: run<rational<16, base2, uint16_t>>(s); break;
		case 14: run<posit<8, 0>>(s); break;
		case 15: run_ext<efloat<4>>(s, [](const std::string& t, efloat<4>& v) { return parse(t, v); }); break;
		case 16: run_ext<erational>(s, [](const std::string& t, erational& v) { return v.parse(t); }); break;
		case 17: run_ext<unum<4, 4, uint8_t>>(s, [](const std::string& t, unum<4, 4, uint8_t>& v) { return parse(t, v); }); break;
		case 18: run_ext<einteger<uint32_t>>(s, [](const std::string& t, einteger<uint32_t>& v) { return parse(t, v); }); break;
		default: run_ext<edecimal>(s, [](const std::string& t, edecimal& v) { return v.parse(t); }); break;
		}
	} catch (const std::exception&) {
	}
	return 0;
}

// Fuzzes the integer<> text parser and its arithmetic (add/sub/mul/div/rem), including the
// multi-block reduce()/idiv division paths, for several block widths.
#include <cstdint>
#include <cstddef>
#include <string>
#include <sstream>
#include <exception>
#include <universal/number/integer/integer.hpp>

using namespace sw::universal;

template<unsigned N, typename BT>
static void run(const std::string& sa, const std::string& sb) {
	integer<N, BT> a, b;
	if (!parse(sa, a)) return;
	if (!parse(sb, b)) return;
	std::ostringstream o;
	o << (a + b) << (a - b) << (a * b);
	if (!b.iszero()) {
		integer<N, BT> q = a / b, r = a % b;
		o << q << r;
		// known-answer property: a == q*b + r (modulo 2^N, always holds in a ring)
		if (!(q * b + r == a)) __builtin_trap();
	}
	o << to_string(a) << (a < b) << (a == b);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size < 3) return -1;
	unsigned sel = data[0] % 8;
	std::string all(reinterpret_cast<const char*>(data + 1), size - 1);
	// the two operands are separated by the first space/newline/comma
	size_t cut = all.find_first_of(" \n,");
	if (cut == std::string::npos) return -1;
	std::string sa = all.substr(0, cut), sb = all.substr(cut + 1);
	try {
		switch (sel) {
		case 0: run<64, uint32_t>(sa, sb); break;
		case 1: run<128, uint32_t>(sa, sb); break;
		case 2: run<256, uint64_t>(sa, sb); break;
		case 3: run<512, uint32_t>(sa, sb); break;
		case 4: run<128, uint8_t>(sa, sb); break;
		case 5: run<96, uint16_t>(sa, sb); break;
		case 6: run<128, uint64_t>(sa, sb); break;
		default: run<256, uint32_t>(sa, sb); break;
		}
	} catch (const std::exception&) {
	}
	return 0;
}

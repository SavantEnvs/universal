// Known-answer oracle for mayhem/test.sh: multi-block integer parse/division and posit parse.
#include <iostream>
#include <universal/number/integer/integer.hpp>
#include <universal/number/posit/posit.hpp>
using namespace sw::universal;
template<unsigned N, typename BT>
static void show(const char* sa, const char* sb) {
	integer<N, BT> a, b;
	if (!parse(sa, a) || !parse(sb, b)) { std::cout << "parse-failed\n"; return; }
	std::cout << (a / b) << ' ' << (a % b) << ' ' << (a + b) << ' ' << (a - b) << ' ' << (a * b) << '\n';
}
int main() {
	show<256, uint32_t>("123456789012345678901234567890123456789", "98765432198765432109876543210");
	show<256, uint64_t>("123456789012345678901234567890123456789", "98765432198765432109876543210");
	show<256, uint8_t>("123456789012345678901234567890123456789", "98765432198765432109876543210");
	posit<32, 2> p;
	if (!parse("2.25", p)) { std::cout << "parse-failed\n"; return 0; }
	p += posit<32, 2>(1.5);
	std::cout << double(p) << '\n';
	return 0;
}

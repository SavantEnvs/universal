// Fuzzes the ZFP block decoder (decode_block), the bitstream reader behind zfpblock::decompress and
// zfparray. The input is a 6-byte header (element type + dimension, maxprec, minexp, maxbits) followed
// by the compressed bytes, which fill the codec's own fixed-size block buffer (zero padded).
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <climits>
#include <universal/number/zfpblock/zfpblock.hpp>

using namespace sw::universal;

template<typename Real, unsigned Dim>
static void run(const uint8_t* d, size_t n, unsigned maxprec, int minexp, size_t maxbits) {
	constexpr size_t MAXB = zfp_max_bytes<Real, Dim>::value;
	uint8_t buf[MAXB] = {};
	std::memcpy(buf, d, n < MAXB ? n : MAXB);
	// the codec's contract: a block never holds more than MAXB bytes
	if (maxbits > MAXB * 8) maxbits = MAXB * 8;
	Real out[zfp_block_size<Dim>::value] = {};
	decode_block<Real, Dim>(buf, MAXB, out, maxprec, maxbits, minexp);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size < 7) return -1;
	unsigned sel = data[0] % 6;
	unsigned maxprec = data[1] % 65;
	int minexp = data[2] == 0 ? INT_MIN : static_cast<int>(static_cast<int8_t>(data[3])) * 8;
	size_t maxbits = static_cast<size_t>(data[4]) | (static_cast<size_t>(data[5]) << 8);
	const uint8_t* p = data + 6;
	size_t n = size - 6;
	switch (sel) {
	case 0: run<float, 1>(p, n, maxprec, minexp, maxbits); break;
	case 1: run<float, 2>(p, n, maxprec, minexp, maxbits); break;
	case 2: run<float, 3>(p, n, maxprec, minexp, maxbits); break;
	case 3: run<double, 1>(p, n, maxprec, minexp, maxbits); break;
	case 4: run<double, 2>(p, n, maxprec, minexp, maxbits); break;
	default: run<double, 3>(p, n, maxprec, minexp, maxbits); break;
	}
	return 0;
}

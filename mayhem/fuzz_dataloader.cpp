// Fuzzes ucalc's data loaders: load_csv (its own entry point reads a file path, so the input is written
// to a scratch file under $TMPDIR and removed again) and parse_vector_literal (inline [a, b, c] text).
#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <exception>
#include <unistd.h>
#include <data_loader.hpp>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size < 1) return -1;
	const char* tmp = std::getenv("TMPDIR");
	std::string path = std::string(tmp ? tmp : "/tmp") + "/fuzz_dataloader_XXXXXX";
	std::string text(reinterpret_cast<const char*>(data + 1), size - 1);
	try {
		if (data[0] & 1) {
			(void)sw::ucalc::parse_vector_literal(text);
		}
		else {
			int fd = mkstemp(path.data());
			if (fd < 0) return 0;
			ssize_t w = write(fd, text.data(), text.size());
			close(fd);
			(void)w;
			try { (void)sw::ucalc::load_csv(path); } catch (...) { unlink(path.c_str()); throw; }
			unlink(path.c_str());
		}
	} catch (const std::exception&) {
	}
	return 0;
}

// Fuzzes ucalc's hand-written MCP/JSON-RPC field extraction and tool->command mapping.
// Input: first line is the tool name, the rest is the JSON arguments / message.
#include <cstdint>
#include <cstddef>
#include <string>
#include <exception>
#include <universal/number/posit/posit.hpp>
#include <universal/number/dd/dd.hpp>
#include <universal/number/qd/qd.hpp>
#include <universal/number/dd_cascade/dd_cascade.hpp>
#include <universal/number/td_cascade/td_cascade.hpp>
#include <universal/number/qd_cascade/qd_cascade.hpp>
#include "tools/ucalc/type_dispatch.hpp"
#include "tools/ucalc/expression.hpp"
#include "tools/ucalc/mcp_server.hpp"

using namespace sw::ucalc;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size < 2) return -1;
	std::string all(reinterpret_cast<const char*>(data), size);
	size_t nl = all.find('\n');
	if (nl == std::string::npos) return -1;
	std::string tool = "ucalc." + all.substr(0, nl);
	std::string json = all.substr(nl + 1);
	try {
		(void)extract_id(json);
		(void)json_get_string(json, "method");
		(void)json_get_object(json, "params");
		(void)json_get_int(json, "id");
		std::string args = json_get_object(json, "arguments");
		(void)tool_to_command(tool, args.empty() ? json : args);
		(void)tool_result_json(json, (size & 1) != 0);
		(void)jsonrpc_error(extract_id(json), -32600, json);
	} catch (const std::exception&) {
	}
	return 0;
}

#include "StackFlowUtil.h"
#include <cstdio>
#include <string>
using namespace StackFlows;
static std::string msg(const char *delta, const char *finish) {
    char b[512];
    snprintf(b, sizeof b, "{\"created\":1765000000,\"data\":{\"delta\":\"%s\",\"finish\":%s,\"index\":3},"
             "\"error\":{\"code\":0,\"message\":\"\"},\"object\":\"llm.utf-8.stream\","
             "\"request_id\":\"llm_inference\",\"work_id\":\"llm.1001\"}", delta, finish);
    return b;
}
int main() {
    std::string d = sample_json_str_get(msg("}", "false"), "data");
    printf("1 delta \"}\"      : data=[%s] delta=[%s]\n", d.c_str(), sample_json_str_get(d, "delta").c_str());
    d = sample_json_str_get(msg("end}", "true"), "data");
    printf("2 last chunk    : finish=[%s]\n", sample_json_str_get(d, "finish").c_str());
    d = sample_json_str_get(msg("C:\\\\", "false"), "data");
    printf("3 delta C:\\\\    : delta=[%s]\n", sample_json_str_get(d, "delta").c_str());
    std::string e = sample_unescapeString("\\uD83D\\uDE00");
    printf("4 \\uD83D\\uDE00  :");
    for (unsigned char c : e) printf(" %02X", c);
    printf("\n5 encode_base64(\"\"):\n");
    fflush(stdout);
    std::string out;
    encode_base64("", out);
    printf("  returned\n");
    return 0;
}

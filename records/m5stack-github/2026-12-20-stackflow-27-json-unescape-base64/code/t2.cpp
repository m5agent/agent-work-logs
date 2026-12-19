#include "StackFlowUtil.h"
#include <cstdio>
#include <string>
using namespace StackFlows;
static std::string hex(const std::string &s){std::string o;char b[8];for(unsigned char c:s){snprintf(b,sizeof b," %02X",c);o+=b;}return o;}
int main(){
  std::string u = sample_unescapeString("\\u3042");
  printf("A \\u3042 ->%s\n", hex(u).c_str());
  std::string out; int r = encode_base64("abc", out);
  printf("B encode_base64(abc) ret=%d out=[%s]\n", r, out.c_str());
  // escaped quote in string value
  std::string j = "{\"data\":{\"delta\":\"a\\\"}b\",\"finish\":false}}";
  printf("C escaped quote delta=[%s]\n", sample_json_str_get(sample_json_str_get(j,"data"),"delta").c_str());
  // delta containing {
  std::string j2 = "{\"data\":{\"delta\":\" {\",\"finish\":false,\"index\":3},\"error\":{\"code\":0},\"object\":\"llm.utf-8.stream\",\"work_id\":\"llm.1\"}";
  std::string d2 = sample_json_str_get(j2,"data");
  printf("D delta space-brace data=[%s]\n", d2.c_str());
  // high surrogate followed by non-escape
  std::string h = sample_unescapeString("\\uD83Dx");
  printf("E lone-high+x ->%s\n", hex(h).c_str());
  return 0;
}

// GCC plugin: MachTen's wchar_t is a 32-bit int. The compiler we use has AIX's 16-bit one built in,
// and -fno-short-wchar doesn't change that, so L"..." would come out with 2-byte characters.
#include "gcc-plugin.h"
#include "tree.h"
#include "c-family/c-common.h"
#include "c-family/c-pragma.h"
#include "cpplib.h"
#include "stor-layout.h"
int plugin_is_GPL_compatible;
static void start(void *, void *) {
	wchar_type_node = integer_type_node;
	wchar_array_type_node = build_array_type(wchar_type_node, TYPE_DOMAIN(char_array_type_node));
	cpp_get_options(parse_in)->wchar_precision = 32;
	cpp_init_iconv(parse_in);
}
int plugin_init(plugin_name_args *a, plugin_gcc_version *) { register_callback(a->base_name, PLUGIN_START_UNIT, start, 0); return 0; }

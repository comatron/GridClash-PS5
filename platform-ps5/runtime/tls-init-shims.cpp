// thread_local variables without dynamic initialisation: the compiler
// references their (absent) init functions weakly. Define them empty so the
// native converter finds no unresolved import.
#define TLS_INIT(sym) extern "C" void sym##_shim() __asm__(#sym); extern "C" void sym##_shim() {}
TLS_INIT(_ZTHN12MessageQueue16thread_singletonE)
TLS_INIT(_ZTHN14ResourceLoader12load_nestingE)
TLS_INIT(_ZTHN16GDScriptLanguage11_call_stackE)
TLS_INIT(_ZTHN16GDScriptLanguage16_call_stack_sizeE)
TLS_INIT(_ZTHN16GDScriptLanguage21_debug_parse_err_lineE)
TLS_INIT(_ZTHN4Node28current_process_thread_groupE)

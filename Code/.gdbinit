set history save on
set history filename ~/.gdb_history
set disassembly-flavor intel
set args test.cmm
start
b Program
continue
b 120
continue
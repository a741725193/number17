"""List large linked RAM symbols for comparison in the CI log."""
import sys
from elftools.elf.elffile import ELFFile

with open(sys.argv[1], "rb") as stream:
    elf = ELFFile(stream)
    items = sorted(((s["st_size"], s.name) for s in elf.get_section_by_name(".symtab").iter_symbols()
                    if 0x20000000 <= s["st_value"] < 0x20010000 and s["st_size"] >= 64),
                   reverse=True)
    symbols = {name: size for size, name in items}
    assert "number17_reply" in symbols and "notification_buffer" in symbols
    assert not any(n.startswith("zmk_rpc_custom_subsystem_response_buffer_") for n in symbols)
    for size, name in items:
        print(f"RAM symbol {size:5} {name}")

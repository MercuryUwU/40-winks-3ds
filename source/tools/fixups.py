# Hand-checked corrections to spimdisasm's function list.
EXTRA_NAMES = {
    0x80037EA0: 'viMgrMain',                # the VI manager's thread; the runtime has its own
    0x8003B7A0: '__osExceptionPreamble',   # exceptasm.s, one piece up to __osEnqueueAndYield
}
SPLITS = []
# Function starts that are really the middle of the function before them
# (spimdisasm splits after a division's "break"; branches cross these).
DROP = {0x80001088, 0x80001224,             # 80001040
        0x8000176C, 0x800017C4, 0x800017F4, # 8000134C
        0x80001FB4, 0x80001FC8, 0x80001FD8, # 80001E1C
        0x8003BD2C}

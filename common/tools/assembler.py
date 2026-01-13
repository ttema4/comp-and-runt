import sys
import struct
import re

# --- OpCode Definitions (Must match BYTECODE.md) ---
OPCODES = {
    'HALT':        0x00,
    'LOAD_CONST':  0x01,
    'LOAD_VAR':    0x02,
    'STORE_VAR':   0x03,
    'POP':         0x04,

    'ADD':         0x10,
    'SUB':         0x11,
    'MUL':         0x12,
    'DIV':         0x13,
    'MOD':         0x14,

    'CMP_EQ':      0x20,
    'CMP_NE':      0x21,
    'CMP_LT':      0x22,
    'CMP_LE':      0x23,
    'CMP_GT':      0x24,
    'CMP_GE':      0x25,

    'JMP':         0x30,
    'JZ':          0x31,
    'CALL':        0x32,
    'RET':         0x33,

    'NEW_ARR':     0x40,
    'NEW_ARR_LIT': 0x41,
    'GET_EL':      0x42,
    'SET_EL':      0x43,

    'PRINT':       0x50,
    'LEN':         0x51,
    'SQRT':        0x52
}

# --- Argument Formats ---
# None = No args
# 'i64' = 8 bytes signed
# 'u16' = 2 bytes unsigned
# 'i32' = 4 bytes signed
ARG_FORMATS = {
    'LOAD_CONST':  'i64',
    'LOAD_VAR':    'u16',
    'STORE_VAR':   'u16',
    'JMP':         'i32',
    'JZ':          'i32',
    'CALL':        'u16',
    'NEW_ARR':     None,  # Size is popped from stack
    'NEW_ARR_LIT': 'u32', 
}

# NEW_ARR pops the array size from the stack (no immediate argument).
# NEW_ARR_LIT takes the array size as an immediate argument (u32).
# See ARG_FORMATS above for how arguments are handled for each opcode.
def parse_asm(filename):
    with open(filename, 'r') as f:
        lines = f.readlines()

    functions = []
    current_func = None
    
    # Global Header Info
    entry_point = 0
    
    # Regex patterns
    re_func_header = re.compile(r'; FUNCTION (\d+): .* \(ID: (\d+)\)')
    re_func_meta   = re.compile(r'; ARGS: (\d+) \| LOCALS: (\d+)')

    for line in lines:
        line = line.strip()
        if not line: continue

        # Parse Entry Point from File Header (if present in comments)
        if "ENTRY:" in line:
            m = re.search(r'ENTRY: (\d+)', line)
            if m: entry_point = int(m.group(1))

        # Parse Function Header
        m_func = re_func_header.search(line)
        if m_func:
            if current_func: functions.append(current_func)
            f_id = int(m_func.group(2))
            current_func = {
                'id': f_id,
                'args': 0,
                'locals': 0,
                'code': bytearray()
            }
            continue

        # Parse Function Meta (Args/Locals)
        m_meta = re_func_meta.search(line)
        if m_meta and current_func:
            current_func['args'] = int(m_meta.group(1))
            current_func['locals'] = int(m_meta.group(2))
            continue

        # Parse Instructions
        # Ignore comments starting with ;
        code_part = line.split(';')[0].strip()
        if not code_part: continue

        # Match instruction: "0000: LOAD_CONST 3" or "LOAD_CONST 3"
        # We allow optional address prefix "XXXX: "
        if ':' in code_part:
            code_part = code_part.split(':', 1)[1].strip()
        
        parts = code_part.split()
        mnemonic = parts[0]
        arg = parts[1] if len(parts) > 1 else None

        if mnemonic not in OPCODES:
            print(f"Error: Unknown opcode '{mnemonic}' in line: {line}")
            sys.exit(1)

        opcode = OPCODES[mnemonic]
        current_func['code'].append(opcode)

        # Handle Arguments
        fmt = ARG_FORMATS.get(mnemonic)
        if fmt:
            if arg is None:
                print(f"Error: Opcode '{mnemonic}' requires argument in line: {line}")
                sys.exit(1)
            
            val = int(arg)
            
            if fmt == 'i64':
                current_func['code'].extend(struct.pack('<q', val)) # q = long long (8 bytes)
            elif fmt == 'u16':
                current_func['code'].extend(struct.pack('<H', val)) # H = unsigned short (2 bytes)
            elif fmt == 'i32':
                current_func['code'].extend(struct.pack('<i', val)) # i = int (4 bytes)
            elif fmt == 'u32':
                current_func['code'].extend(struct.pack('<I', val)) # I = unsigned int (4 bytes)

    if current_func:
        functions.append(current_func)

    return entry_point, functions

def write_bin(filename, entry_point, functions):
    with open(filename, 'wb') as f:
        # 1. Header
        # Magic: "PROG" (0x50524F47)
        f.write(b'PROG')
        # Entry Point (u32)
        f.write(struct.pack('<I', entry_point))
        # Func Count (u32)
        f.write(struct.pack('<I', len(functions)))

        # 2. Function Table
        for func in functions:
            # ID (u16)
            f.write(struct.pack('<H', func['id']))
            # Args (u8)
            f.write(struct.pack('<B', func['args']))
            # Locals (u16)
            f.write(struct.pack('<H', func['locals']))
            # Size (u32)
            f.write(struct.pack('<I', len(func['code'])))
            # Code (bytes)
            f.write(func['code'])

    print(f"Successfully wrote {filename}")
    print(f"  Entry Point: {entry_point}")
    print(f"  Functions: {len(functions)}")

if __name__ == '__main__':
    if len(sys.argv) < 3:
        print("Usage: python3 assembler.py <input.asm> <output.bin>")
        sys.exit(1)

    input_asm = sys.argv[1]
    output_bin = sys.argv[2]

    entry, funcs = parse_asm(input_asm)
    write_bin(output_bin, entry, funcs)

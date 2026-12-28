"""The blocks of the tape, and the lines of a BASIC program in one."""
import sys

TOKENS = ("RND INKEY$ PI FN POINT SCREEN$ ATTR AT TAB VAL$ CODE VAL LEN SIN COS TAN ASN ACS ATN LN EXP "
          "INT SQR SGN ABS PEEK IN USR STR$ CHR$ NOT BIN OR AND <= >= <> LINE THEN TO STEP DEF_FN CAT "
          "FORMAT MOVE ERASE OPEN# CLOSE# MERGE VERIFY BEEP CIRCLE INK PAPER FLASH BRIGHT INVERSE OVER "
          "OUT LPRINT LLIST STOP READ DATA RESTORE NEW BORDER CONTINUE DIM REM FOR GO_TO GO_SUB INPUT "
          "LOAD LIST LET PAUSE NEXT POKE PRINT PLOT RUN SAVE RANDOMIZE IF CLS DRAW CLEAR RETURN COPY").split()


def blocks(tape):
    """(offset of the data in the file, flag, data without flag and checksum)"""
    at = 0
    while at < len(tape):
        n = tape[at] | tape[at + 1] << 8
        body = tape[at + 2:at + 2 + n]
        x = 0
        for c in body:
            x ^= c
        if x or len(body) != n:
            sys.exit("block at %d is damaged" % at)
        yield at + 3, body[0], body[1:-1]
        at += 2 + n


def lines(program):
    """(offset of the text in the block, line number, text)"""
    at = 0
    while at < len(program):
        number = program[at] << 8 | program[at + 1]
        n = program[at + 2] | program[at + 3] << 8
        if number > 9999:
            return
        yield at + 4, number, program[at + 4:at + 4 + n]
        at += 4 + n


def show(text):
    """A line as the Spectrum lists it. Control codes are {hex}."""
    out, i, quoted = "", 0, False
    while i < len(text):
        c = text[i]
        if c == 13:
            break
        if c == 14 and not quoted:
            i += 6
            continue
        if 16 <= c <= 23:
            n = 2 if c >= 22 else 1
            out += "{%s}" % text[i:i + n + 1].hex()
            i += n + 1
            continue
        if c == 34:
            quoted = not quoted
        if c >= 165:
            word = TOKENS[c - 165].replace("_", " ")
            out += word if c < 168 else " " + word + " "
        elif c >= 144:
            out += "[%s]" % chr(c - 144 + 65)
        elif c >= 128:
            out += "{g%d}" % (c - 128)
        elif c >= 32:
            out += chr(c)
        else:
            out += "{%02x}" % c
        i += 1
    return out


if __name__ == "__main__":
    for at, flag, data in blocks(open(sys.argv[1], "rb").read()):
        if flag == 0:
            print("\n#### header", data[0], data[1:11], [data[i] | data[i + 1] << 8 for i in (11, 13, 15)])
            kind, prog = data[0], data[15] | data[16] << 8
        elif kind == 0:
            print("#### program at", at, "length", len(data), "variables from", prog)
            for o, number, text in lines(data[:prog]):
                print(number, show(text))
            print("variables:", data[prog:][:200].hex())
        else:
            print("#### bytes at", at, "length", len(data))

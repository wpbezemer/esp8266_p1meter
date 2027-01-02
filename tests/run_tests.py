#!/usr/bin/env python3
"""Draait de host-tests: haalt de echte functies uit de firmware, voegt ze in de
testbestanden in, compileert met g++ en draait ze. Exit code 0 = alles goed.

Gebruik:  python3 tests/run_tests.py
"""
import os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'esp8266_p1meter')

def read(name):
    with open(os.path.join(SRC, name), encoding='utf-8') as f:
        return f.read()

INO = read('esp8266_p1meter.ino')
SETTINGS = read('settings.h')
VARIABLES = read('variables.h')
CRASHGUARD = read('crashguard.h')
IMPROV = read('improv.h')
HISTORY = read('history.h')
ALARM = read('alarm.h')
POWERLOG = read('powerlog.h')

def between(text, start, end, include_end=False):
    i = text.index(start)
    j = text.index(end, i)
    return text[i:j + (len(end) if include_end else 0)]

def function(text, signature):
    """Volledige functie-definitie (niet de forward declaration) vanaf signature."""
    m = re.search(re.escape(signature) + r'[^;{]*\{', text)
    if not m:
        sys.exit(f'Functie niet gevonden: {signature}')
    j = text.index('\n}\n', m.start()) + 3
    return text[m.start():j]

def gen_parse():
    parts = [
        between(SETTINGS, '#define P1_MAXLINELENGTH', '// * The version'),
        between(SETTINGS, 'struct SensorConfig', 'enum MetricType'),
        between(VARIABLES, 'long CONSUMPTION_LOW_TARIF;', '// table for Home Assistant'),
        between(INO, 'enum RawState', 'bool lineContinues = false;', include_end=True),
        'bool validateTelegram(int len);\nbool decode_telegram(int len);',
        '#define P1_HOST_TEST',
        HISTORY.replace('#pragma once', ''),
        POWERLOG.replace('#pragma once', ''),
        'static int g_histSaves = 0, g_histRecords = 0;\nvoid histSave() { g_histSaves++; }\nvoid histRecord() { g_histRecords++; }\nvoid alarmCheck() {}',
    ]
    for sig in ['unsigned int CRC16(', 'int FindCharInArrayRev(', 'long getValue(', 'bool getStringValue(',
                'void rawAppend(', 'void rawFree(', 'void read_p1_hardwareserial(',
                'bool validateTelegram(']:
        parts.append(function(INO, sig))
    parts.append(between(INO, '// M-Bus apparaten', 'bool decode_telegram(int len) {'))
    parts.append(function(INO, 'bool decode_telegram('))
    return '\n'.join(parts)

def gen_crashguard():
    g = CRASHGUARD
    g = g.replace('#include <user_interface.h>', '')
    g = re.sub(r'#define RTC_STATE_ADDR\s+\S+', '#define RTC_STATE_ADDR ((uintptr_t)g_rtc)', g)
    # Op een 64-bit computer passen pointers niet in uint32_t (op de ESP wel)
    g = g.replace('uint32_t stack, uint32_t stack_end)', 'uintptr_t stack, uintptr_t stack_end)')
    g = g.replace('for (uint32_t p = stack;', 'for (uintptr_t p = stack;')
    return g

def gen_identity():
    return '\n'.join([
        between(INO, 'char deviceName[32]', 'bool validDeviceName'),
        function(INO, 'bool validDeviceName('),
        function(INO, 'void identitySetup('),
    ])

def gen_output():
    parts = [
        between(SETTINGS, 'struct SensorConfig', 'enum MetricType'),
        between(VARIABLES, 'long CONSUMPTION_LOW_TARIF;', '// table for Home Assistant'),
        'bool capacitySeen = false;',
    ]
    parts.append(function(INO, 'void printJsonString('))
    parts.append(between(INO, '// Waarde in duizendsten', '// Print naar een vaste buffer'))
    return '\n'.join(parts)

def gen_history():
    return HISTORY.replace('#pragma once', '')

def gen_alarm():
    return ALARM.replace('#pragma once', '')

def gen_powerlog():
    return POWERLOG.replace('#pragma once', '')

def gen_improv():
    return IMPROV.replace('#pragma once', '')

TESTS = {
    'test_parse.cpp': gen_parse,
    'test_crashguard.cpp': gen_crashguard,
    'test_identity.cpp': gen_identity,
    'test_improv.cpp': gen_improv,
    'test_output.cpp': gen_output,
    'test_history.cpp': gen_history,
    'test_alarm.cpp': gen_alarm,
    'test_powerlog.cpp': gen_powerlog,
}

def main():
    failed = []
    with tempfile.TemporaryDirectory() as tmp:
        for name, gen in TESTS.items():
            with open(os.path.join(HERE, name), encoding='utf-8') as f:
                src = f.read().replace('//@@GENERATED@@', gen())
            cpp = os.path.join(tmp, name)
            with open(cpp, 'w', encoding='utf-8') as f:
                f.write(src)
            exe = cpp[:-4]
            r = subprocess.run(['g++', '-std=gnu++17', '-w', '-I', HERE, '-o', exe, cpp], capture_output=True, text=True)
            if r.returncode:
                print(f'{name}: COMPILEERFOUT\n{r.stderr[:3000]}')
                failed.append(name)
                continue
            if subprocess.run([exe]).returncode:
                failed.append(name)
    if failed:
        print('MISLUKT:', ', '.join(failed))
        return 1
    print('Alle tests geslaagd')
    return 0

if __name__ == '__main__':
    sys.exit(main())

"""Per filter instance: ordered KS property calls (set GUID, Get/Set, id, flags, result) and pin events."""
import re
import sys

NAMES = {'1CB79112': 'EXT', 'F1F3E261': 'PERFRAME?', 'C6E13370': 'CAMCTRL', 'C6E13360': 'VIDPROCAMP',
         '1F5D9E2E': 'VIDCTRL?'}
rx_rfc = re.compile(r'CCaptureFilter_RFC::CCaptureFilter_RFC')
rx_guid = re.compile(r'(Get|Set)Property Set Guid = \{ ([0-9A-F]+) ')
rx_call = re.compile(r'\{CCaptureFilter::(Get|Set)Property\} (?:Get|Set)Property Id \[(\d+)\] Flag \[([0-9a-fx]+)\] Result \[([0-9a-fx]+)\]')
rx_pin = re.compile(r'\{CPin::SetState\} \[(\w+)\] (\w+ -> \w+)|CreateVideoCapturePinFactory|\{CPin::InitializeVideoInfoHeader\} \[(\w+)\] pinSize=\(W:(\d+), H:(\d+)\)')


def main():
    inst = []
    guid = '?'
    for line in open(sys.argv[1], encoding='utf-8', errors='replace'):
        if rx_rfc.search(line):
            inst.append([])
            continue
        if not inst:
            continue
        m = rx_guid.search(line)
        if m:
            guid = NAMES.get(m.group(2), m.group(2))
            continue
        m = rx_call.search(line)
        if m:
            g, pid, fl, res = m.groups()
            item = '%s %s[%s] f=%s r=%s' % (g, guid, pid, fl, res)
            if inst[-1] and inst[-1][-1][0] == item:
                inst[-1][-1][1] += 1
            else:
                inst[-1].append([item, 1])
            continue
        m = rx_pin.search(line)
        if m:
            item = 'PIN ' + (('%s %s' % (m.group(1), m.group(2))) if m.group(1) else
                             ('%s %sx%s' % (m.group(3), m.group(4), m.group(5)) if m.group(3) else 'CreateVideoCapturePinFactory'))
            inst[-1].append([item, 1])
    which = [int(x) for x in sys.argv[2].split(',')] if len(sys.argv) > 2 else range(len(inst))
    print('%d instances' % len(inst))
    for i in which:
        if i >= len(inst):
            continue
        print('--- instance %d (%d entries)' % (i, len(inst[i])))
        for item, n in inst[i]:
            print('   %s%s' % (item, ' x%d' % n if n > 1 else ''))


if __name__ == '__main__':
    main()

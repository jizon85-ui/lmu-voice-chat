#!/usr/bin/env python3
# 피트 명령 말투 시험 문장을 만든다. 기대 결과는 문장을 만든 뜻에서 바로 정한다 (해석기를 쓰지 않는다).
# 출력: <mode>\t<문장>\t<기대 결과>.  mode: p 피트 명령만, b 채팅과 함께, * 둘 다
import random, itertools
R = random.Random(20261228)
out = {}
def put(text, want, mode='*'):
    text = ' '.join(text.split())
    if text not in out: out[text] = (mode, want)

NATIVE = {1:'한',2:'두',3:'세',4:'네',5:'다섯',6:'여섯',7:'일곱',8:'여덟',9:'아홉',10:'열',11:'열한',12:'열두',13:'열세',14:'열네',15:'열다섯',16:'열여섯',17:'열일곱',18:'열여덟',19:'열아홉',20:'스무'}
def sino(n):
    d = '영일이삼사오육칠팔구'; s = ''
    if n >= 100: s += ('' if n // 100 == 1 else d[n // 100]) + '백'; n %= 100
    if n >= 10: s += ('' if n // 10 == 1 else d[n // 10]) + '십'; n %= 10
    if n or not s: s += d[n]
    return s

FUELW = ['연료', '기름', '에너지', '가상 에너지', '주유']
def amounts():
    a = []
    for n in range(1, 21):
        for f in ['{}랩', '{} 랩', '{}바퀴', '{} 바퀴']: a.append((f.format(n), n, 'p'))
        a.append((NATIVE[n] + ' 랩', n, 'p')); a.append((NATIVE[n] + '랩', n, 'p')); a.append((NATIVE[n] + ' 바퀴', n, 'p'))
        a.append((sino(n) + ' 랩', n, 'p')); a.append((sino(n) + '랩', n, 'p'))
    for n in [5, 10, 15, 20, 25, 30, 40, 45, 50, 55, 60, 70, 75, 80, 90, 100]:
        for f in ['{}퍼센트', '{} 퍼센트', '{}%', '{}프로', '{} 프로']: a.append((f.format(n), n, '%'))
        a.append((sino(n) + ' 퍼센트', n, '%')); a.append((sino(n) + '프로', n, '%'))
    for n in [5, 10, 20, 30, 35, 40, 50, 60, 75, 80, 100, 110]:
        for f in ['{}리터', '{} 리터', '{}L']: a.append((f.format(n), n, 'L'))
        a.append((sino(n) + ' 리터', n, 'L'))
    return a
AM = amounts()
FUEL_T = ['{f} {a}', '{f} {a} 넣어', '{f} {a} 넣어줘', '{f} {a}로', '{f} {a}로 맞춰', '{f} {a}만', '{f}는 {a}', '{f} {a} 채워', '{f} {a}로 설정', '{f} {a} 넣어 주세요', '{f} {a}만 넣어', '{f} {a}로 해줘', '{f} {a} 주유', '{f}를 {a}로 맞춰줘', '{f} {a}까지', '{f} {a}로 바꿔']
def fuel_phrase():
    a, n, u = R.choice(AM); f = R.choice(FUELW); t = R.choice(FUEL_T)
    return t.format(f=f, a=a), 'F1:%g%s' % (n, u)
# 연료: 숫자마다 한 번씩은 꼭 넣는다
for a, n, u in AM:
    f = R.choice(FUELW); t = R.choice(FUEL_T); put(t.format(f=f, a=a), 'F1:%g%s' % (n, u))
for a, n, u in R.sample(AM, 60): put(R.choice(['{a} 넣어', '{a} 넣어줘', '{a}만 넣어', '{a} 주유해']).format(a=a), 'F1:%g%s' % (n, u), 'p')   # 연료라는 말 없이
FULL = ['{f} 가득', '{f} 가득 채워', '{f} 만땅', '{f} 풀로', '{f} 최대로', '{f} 꽉 채워', '{f} 가득 넣어줘', '{f} 풀로 채워', '{f} 끝까지 채워', '{f} 다 채워']
FNONE = ['{f} 넣지 마', '{f} 안 넣어', '{f} 필요 없어', '{f} 없이', '{f} 넣지 말고', '{f}는 넣지 마', '{f} 안 넣을게', '{f} 빼고']
for f in ['연료', '기름', '에너지']:
    for t in FULL: put(t.format(f=f), 'F2')
    for t in FNONE: put(t.format(f=f), 'F3')
for t in ['주유하지 마', '주유 안 해', '주유 없이', '급유하지 마']: put(t, 'F3')

# 타이어 자리
ONE = {1: ['전방 좌측', '좌측 전방', '앞 왼쪽', '왼쪽 앞', '앞쪽 왼쪽', '프론트 레프트', '전방 왼쪽', '좌측 앞', '앞 좌측'],
       2: ['전방 우측', '우측 전방', '앞 오른쪽', '오른쪽 앞', '앞쪽 오른쪽', '프론트 라이트', '전방 오른쪽', '우측 앞', '앞 우측'],
       4: ['후방 좌측', '좌측 후방', '뒤 왼쪽', '왼쪽 뒤', '뒤쪽 왼쪽', '리어 레프트', '후방 왼쪽', '좌측 뒤', '뒤 좌측'],
       8: ['후방 우측', '우측 후방', '뒤 오른쪽', '오른쪽 뒤', '뒤쪽 오른쪽', '리어 라이트', '후방 오른쪽', '우측 뒤', '뒤 우측']}
PAIR = {3: ['앞', '앞쪽', '전방', '프론트', '앞에'], 12: ['뒤', '뒤쪽', '후방', '리어', '뒷'], 5: ['왼쪽', '좌측'], 10: ['오른쪽', '우측']}
ALLW = ['', '전체', '모든', '전부', '네 개', '4개', '네 개 다']
ACT = [('교체', 0), ('교체해', 0), ('교체해줘', 0), ('갈아', 0), ('갈아줘', 0), ('바꿔', 0), ('바꿔줘', 0), ('변경', 0), ('교환', 0), ('교체해 주세요', 0), ('갈아 끼워', 0),
       ('새걸로 교체', 1), ('새걸로', 1), ('새 타이어로 교체', 1), ('새거로 바꿔', 1), ('새것으로 교체', 1), ('새로 갈아', 1)]
COMP = {0: ['소프트'], 1: ['미디엄', '미디움'], 2: ['하드'], 3: ['웻', '웨트', '레인']}
def tyre_phrase(mask_words, mask):
    act, fresh = R.choice(ACT); p = mask_words
    c = R.choice([-1, -1, -1, 0, 1, 2, 3]); cw = R.choice(COMP[c]) if c >= 0 else ''
    forms = ['{p} 타이어 {act}', '{p} 타이어만 {act}', '{p} 타이어를 {act}'] if c < 0 else ['{p} 타이어 {cw}로 {act}', '{p} 타이어 {cw}', '{p} {cw} 타이어로 {act}', '{p} 타이어만 {cw}로 {act}', '{p} 타이어는 {cw}로 {act}']
    t = R.choice(forms).format(p=p, act=act, cw=cw)
    if '{act}' not in t and c >= 0 and act not in t: fresh = fresh if act in t else 0
    fr = 1 if any(w in t for w in ['새걸', '새 타이어', '새거', '새것', '새로']) else 0
    return t, 'T1:%d:%d:%d' % (mask, c, fr)
for m, ws in list(ONE.items()) + list(PAIR.items()):
    for w in ws:
        for _ in range(5): put(*tyre_phrase(w, m))
        put('타이어 %s만 교체' % w, 'T1:%d:-1:0' % m); put('타이어 %s 교체해줘' % w, 'T1:%d:-1:0' % m)
for w in ALLW:
    for _ in range(6): put(*tyre_phrase(w, 15))
for c, ws in COMP.items():
    for w in ws:
        for t in ['{w} 타이어로 교체', '타이어 {w}로 교체', '타이어 {w}', '{w} 타이어', '{w} 타이어로 바꿔줘', '타이어 {w}로 갈아줘', '전부 {w} 타이어로']: put(t.format(w=w), 'T1:15:%d:0' % c)
# 여러 자리를 한 문장에
SEP = [', ', ' ', '하고 ', ' 그리고 ', '이랑 ']
keys = list(ONE)
for _ in range(140):
    k = R.sample(keys, R.choice([2, 2, 2, 3])); mask = sum(k); ws = [R.choice(ONE[x]) for x in k]
    form = R.choice([0, 0, 1])
    act, fr = R.choice(ACT)
    if form == 0: s = ws[0]; [s := s + R.choice(SEP) + w for w in ws[1:]]; t = s + ' 타이어 ' + act
    else: t = (' 타이어' + R.choice(['하고 ', ', ', '랑 ', ' 그리고 '])).join(ws) + ' 타이어 ' + act
    put(t, 'T1:%d:-1:%d' % (mask, fr))
for a, b, m in [('앞', '뒤 왼쪽', 7), ('뒤', '앞 오른쪽', 14), ('왼쪽', '뒤 오른쪽', 13), ('오른쪽', '앞 왼쪽', 11), ('전방', '후방 우측', 11), ('후방', '전방 좌측', 13)]:
    for sep in [' 타이어하고 ', ' 타이어, ', ' 타이어랑 ']: put(a + sep + b + ' 타이어 교체', 'T1:%d:-1:0' % m)
TNONE = ['타이어 변경 없음', '타이어 변경없음', '타이어 그대로', '타이어 교체하지 마', '타이어 안 갈아', '타이어 유지', '타이어 놔둬', '타이어 교체 안 해', '타이어는 그대로 둬', '타이어 바꾸지 마', '타이어 교체 없이', '타이어 냅둬',
         '타이어 교체 안 함', '타이어 갈지 마', '타이어 변경하지 마', '타이어는 안 바꿔', '타이어 교체 금지', '타이어 그대로 가', '타이어 교체는 하지 마', '타이어 교체 필요 없어', '타이어 안 바꿀게', '타이어 변경 안 함']
for t in TNONE: put(t, 'T0')

REP = {0: ['수리 금지', '수리하지 마', '수리 안 해', '수리 안 함', '수리 없이', '데미지 수리 금지', '대미지 수리하지 마', '고치지 마', '수리 필요 없어', '수리는 하지 마', '데미지 수리 안 함', '수리 금지로', '수리 금지로 해줘', '수리 하지마', '대미지 수리 금지', '수리 생략', '수리는 빼고', '수리 없음', '수리 안 할게', '차 고치지 마'],
       2: ['차체 수리', '차체만 수리', '차체만 고쳐', '바디 수리', '섀시 수리', '데미지 차체 수리', '차체 수리해줘', '외관만 수리', '대미지 차체 수리', '차체만 수리해줘', '차체 수리로', '바디만 수리', '차체만 고쳐줘', '수리는 차체만', '데미지는 차체만 수리'],
       1: ['모두 수리', '전부 수리', '다 고쳐', '전체 수리', '수리해', '수리해줘', '데미지 모두 수리', '풀 수리', '모든 수리', '싹 다 수리', '전부 다 고쳐줘', '수리 모두', '대미지 모두 수리', '모두 수리해줘', '데미지 수리', '전부 고쳐', '차 수리해줘', '다 수리해', '수리 전부', '모두 다 수리']}
for r, ws in REP.items():
    for w in ws: put(w, 'R%d' % r)
BR = {1: ['브레이크 교체', '브레이크 교체해줘', '브레이크 갈아', '브레이크 바꿔', '브레이크 패드 교체', '브레이크 새걸로', '브레이크 갈아줘', '브레이크 교환', '브레이크 바꿔줘', '브레이크도 교체'],
      0: ['브레이크 교체하지 마', '브레이크 그대로', '브레이크 교체 안 함', '브레이크 놔둬', '브레이크 교체 안 해', '브레이크는 그대로', '브레이크 바꾸지 마', '브레이크 유지', '브레이크 교체 없이']}
for r, ws in BR.items():
    for w in ws: put(w, 'B%d' % r)
for v in [0.8, 0.85, 0.86, 0.9, 0.95, 1.0, 0.75, 0.88]:
    for t in ['연료 비율 {v}', '연료비율 {v}로', '연료 비율 {v}로 맞춰', '연료비 {v}', '연료 비율을 {v}로', '퓨얼 레이시오 {v}', '연료 비율 {v}로 바꿔']: put(t.format(v=v), 'Q%.2f' % v)
for v in [80, 85, 90, 95]: put('연료 비율 %d' % v, 'Q%.2f' % (v / 100))

# 윙, 그릴, 압력, 덕트
for v in ['4.8', '5', '6.5', '7.0', '3', '5.5', '8']:
    for t in ['후방 윙 {v}', '리어 윙 {v}', '윙 {v}', '뒷 윙 {v}으로', '윙 {v}도', '리어윙 {v}', '후방 윙 {v}로 맞춰', '윙을 {v}로']: put(t.format(v=v), 'I4:{c}:%g:0:0' % float(v))
for t, s in [('윙 올려', 1), ('윙 내려', -1), ('후방 윙 올려줘', 1), ('리어 윙 낮춰', -1), ('윙 높여', 1), ('윙 내려줘', -1)]: put(t, 'I4:{c}:-:%d:0' % s)
for t, s in [('윙 1 올려', 1), ('윙 2 내려', -1), ('후방 윙 1 올려줘', 1)]: put(t, 'I4:{c}:%s:%d:0' % (t.split()[-2], s))
for v in [0, 1, 2, 3, 4]:
    for t in ['그릴 {v}', '그릴 {v}번', '라디에이터 {v}', '그릴 {v}로', '그릴을 {v}로 맞춰', '라디에이터 그릴 {v}']: put(t.format(v=v), 'I5:15:%d:0:0' % v)
PW = ['타이어 압력', '공기압', '타이어 공기압', '압력']
PPOS = [('', 15)] + [(w, 3) for w in ['앞', '전방', '앞쪽']] + [(w, 12) for w in ['뒤', '후방', '뒤쪽']] + [(w, 5) for w in ['왼쪽', '좌측']] + [(w, 10) for w in ['오른쪽', '우측']] + [(ONE[k][i], k) for k in ONE for i in (0, 2, 3)]
for p, m in PPOS:
    for _ in range(4):
        w = R.choice(PW); v = R.choice([130, 134, 136, 138, 140, 142, 145, 150])
        put(R.choice(['{p} {w} {v}', '{p} {w} {v}으로', '{p} {w} {v}으로 맞춰', '{p} {w}을 {v}으로', '{p} {w} {v} 킬로파스칼']).format(p=p, w=w, v=v), 'I6:%d:%d:0:0' % (m, v))
    put('%s %s 올려' % (p, R.choice(PW)), 'I6:%d:-:1:0' % m); put('%s %s 내려줘' % (p, R.choice(PW)), 'I6:%d:-:-1:0' % m)
    put('%s %s 2 올려' % (p, R.choice(PW)), 'I6:%d:2:1:0' % m); put('%s %s 1 내려' % (p, R.choice(PW)), 'I6:%d:1:-1:0' % m)
for p, m in [('', 15), ('앞', 3), ('전방', 3), ('프론트', 3), ('뒤', 12), ('후방', 12), ('리어', 12)]:
    for v in [0, 10, 20, 30, 40, 50]:
        put(R.choice(['{p} 브레이크 덕트 {v}%', '{p} 브레이크 덕트 {v}퍼센트', '{p} 브레이크 덕트 {v}', '{p} 덕트 {v}퍼센트', '{p} 브레이크 덕트 {v}프로로']).format(p=p, v=v), 'I7:%d:%d:0:0' % (m, v))
    put('%s 브레이크 덕트 열어' % p, 'I7:%d:-:0:1' % m); put('%s 브레이크 덕트 열기' % p, 'I7:%d:-:0:1' % m); put('%s 덕트 오픈' % p, 'I7:%d:-:0:1' % m)

# 여러 명령을 한 문장에
def rep_phrase():
    r = R.choice([0, 1, 2]); return R.choice(REP[r]), 'R%d' % r
def tyre_any():
    k = R.choice(list(ONE) + list(PAIR) + [15])
    w = R.choice(ONE[k]) if k in ONE else R.choice(PAIR[k]) if k in PAIR else R.choice(ALLW)
    return tyre_phrase(w, k)
def tnone(): return R.choice(TNONE), 'T0'
def br(): r = R.choice([0, 1]); return R.choice(BR[r]), 'B%d' % r
ORDER = 'FTRBQI'
def join(parts):
    texts = [p[0] for p in parts]; sigs = sorted([p[1] for p in parts], key=lambda s: ORDER.index(s[0]))
    s = texts[0]
    for t in texts[1:]: s += R.choice([', ', ' 그리고 ', ' ', '하고 ', ', 그리고 ']) + t
    return s, ' '.join(sigs)
for _ in range(260):
    kinds = R.sample(['F', 'T', 'R', 'B'], R.choice([2, 2, 3]))
    parts = []
    for k in kinds:
        parts.append(fuel_phrase() if k == 'F' else (tyre_any() if R.random() < 0.75 else tnone()) if k == 'T' else rep_phrase() if k == 'R' else br())
    put(*join(parts))

# 영어
EN = [('fuel 5 laps', 'F1:5p'), ('add 20 liters of fuel', 'F1:20L'), ('fuel to 60 percent', 'F1:60%'), ('fuel fill it up', 'F2'), ('fuel full', 'F2'), ('no fuel', 'F3'), ('fuel 8 laps please', 'F1:8p'), ('energy 50 percent', 'F1:50%'),
      ('put in 30 litres of fuel', 'F1:30L'), ('fuel for 12 laps', 'F1:12p'), ('change all four tires', 'T1:15:-1:0'), ('change tyres', 'T1:15:-1:0'), ('new tires', 'T1:15:-1:1'), ('front tires only', 'T1:3:-1:0'), ('change front tyres', 'T1:3:-1:0'),
      ('rear tires change', 'T1:12:-1:0'), ('new front left tyre', 'T1:1:-1:1'), ('change the front right tire', 'T1:2:-1:0'), ('rear left tyre change', 'T1:4:-1:0'), ('change rear right tire', 'T1:8:-1:0'), ('left side tires change', 'T1:5:-1:0'),
      ('right side tyres change', 'T1:10:-1:0'), ('soft tyres', 'T1:15:0:0'), ('medium tires', 'T1:15:1:0'), ('hard tyres', 'T1:15:2:0'), ('wet tires', 'T1:15:3:0'), ('change to soft tires', 'T1:15:0:0'), ('no tire change', 'T0'), ('keep the tires', 'T0'),
      ('tyres stay', 'T0'), ("don't change tyres", 'T0'), ('no new tires', 'T0'), ('repair all damage', 'R1'), ('repair everything', 'R1'), ('fix the car', 'R1'), ('no repairs', 'R0'), ("don't repair", 'R0'), ('no repair', 'R0'), ('repair body only', 'R2'),
      ('body repair', 'R2'), ('change brakes', 'B1'), ('replace brakes', 'B1'), ('new brakes', 'B1'), ('keep brakes', 'B0'), ('no brake change', 'B0'), ('rear wing 5', 'I4:{c}:5:0:0'), ('wing 6.5', 'I4:{c}:6.5:0:0'), ('wing up', 'I4:{c}:-:1:0'), ('wing down', 'I4:{c}:-:-1:0'),
      ('tyre pressure 140', 'I6:15:140:0:0'), ('front tire pressure 138', 'I6:3:138:0:0'), ('rear tyre pressure 142', 'I6:12:142:0:0'), ('front brake duct 30 percent', 'I7:3:30:0:0'), ('rear brake duct open', 'I7:12:-:0:1'), ('fuel ratio 0.9', 'Q0.90'),
      ('fuel 10 laps and change all tires', 'F1:10p T1:15:-1:0'), ('fuel 40 liters, no tire change', 'F1:40L T0'), ('change front tyres and fuel 6 laps', 'F1:6p T1:3:-1:0'), ('new tires and repair everything', 'T1:15:-1:1 R1'), ('fuel 5 laps, soft tyres, no repairs', 'F1:5p T1:15:0:0 R0'),
      ('front left and rear right tyres change', 'T1:9:-1:0'), ('front right, rear right tires new', 'T1:10:-1:1'), ('change front left and front right tyres', 'T1:3:-1:0'), ('grille 2', 'I5:15:2:0:0'), ('radiator 3', 'I5:15:3:0:0')]
for t, s in EN: put(t, s)

# 채팅과 함께 쓸 때 피트 명령으로 보면 안 되는 말
CHAT = ['미안합니다', '죄송합니다 제 실수예요', '먼저 가세요', '고맙습니다', '좋은 레이스였습니다', '타이어가 다 닳았어요', '연료가 부족해요', '브레이크가 안 들어요', '뒤에서 받았어요 미안해요', '앞차가 너무 느려요', '피트 들어갑니다',
        '비가 오네요', '한 바퀴 남았어요', '수고하셨습니다', '오른쪽으로 비켜 주세요', '왼쪽으로 갑니다', '3번 코너에서 사고 났어요', '5분 남았습니다', '타이어 온도가 너무 높아요', '연료 아끼면서 갈게요', '지금 2등이에요', '10초 페널티 받았어요',
        'sorry about that', 'thank you', 'good race', 'my tires are gone', 'I am out of fuel', 'go ahead', 'pitting this lap', 'blue flag', 'sorry my brakes failed', 'you can pass on the left', '2 laps to go', 'nice move', 'see you next race', 'box this lap']
for t in CHAT: put(t, '-', 'b')


# 바퀴라고 말하는 경우, 그 밖의 자연스러운 말
EXTRA = [('앞바퀴 교체', 'T1:3:-1:0'), ('뒷바퀴 갈아줘', 'T1:12:-1:0'), ('왼쪽 앞바퀴만 교체', 'T1:1:-1:0'), ('오른쪽 뒷바퀴 교체해줘', 'T1:8:-1:0'), ('바퀴 네 개 다 교체', 'T1:15:-1:0'), ('바퀴 전부 교체', 'T1:15:-1:0'), ('앞바퀴 두 개 갈아', 'T1:3:-1:0'),
         ('뒷바퀴만 새걸로 바꿔', 'T1:12:-1:1'), ('타이어만 갈아', 'T1:15:-1:0'), ('타이어 네 짝 다 갈아', 'T1:15:-1:0'), ('타이어 4개 다 교체', 'T1:15:-1:0'), ('타이어 두 개만 교체 앞에', 'T1:3:-1:0'), ('5랩치 기름', 'F1:5p'), ('기름 5랩치 넣어줘', 'F1:5p'),
         ('5랩 분량 연료', 'F1:5p'), ('연료 50', 'F1:50-'), ('기름 30 넣어', 'F1:30-'), ('연료는 7랩만', 'F1:7p'), ('연료만 5랩 넣어', 'F1:5p'), ('기름 좀 10랩만 넣어줘', 'F1:10p'), ('전반 좌측 타이어 세 타이어로 교체', 'T1:1:-1:1'), ('후반 우측 타이어 교체', 'T1:8:-1:0'),
         ('데미지 샤스 수리', 'R2'), ('섀시만 수리', 'R2'), ('타이어 전부 교체하고 차체만 수리', 'T1:15:-1:0 R2'), ('차체만 수리하고 타이어 전부 교체', 'T1:15:-1:0 R2'), ('연료 넣지 말고 타이어만 교체', 'F3 T1:15:-1:0'), ('타이어는 그대로 두고 기름만 5랩', 'F1:5p T0'),
         ('타이어 말고 연료만 20리터', 'F1:20L T0'), ('수리는 하지 말고 타이어 4개 교체', 'T1:15:-1:0 R0'), ('브레이크는 놔두고 타이어만 교체', 'T1:15:-1:0 B0'), ('연료 가득 넣고 타이어 전부 새걸로', 'F2 T1:15:-1:1'), ('기름 가득 타이어 그대로 수리 금지', 'F2 T0 R0'),
         ('앞 타이어 압력 138 뒤 타이어 압력 142', 'I6:12:142:0:0 I6:3:138:0:0'), ('연료 5랩 타이어 압력 140', 'F1:5p I6:15:140:0:0'), ('후방 윙 5.5 그리고 연료 8랩', 'F1:8p I4:12:5.5:0:0'), ('연료 비율 0.9 연료 10랩', 'F1:10p Q0.90'),
         ('타이어 교체 연료 60퍼센트 브레이크 교체', 'F1:60% T1:15:-1:0 B1'), ('전방 좌측 타이어 미디엄 100%로 교체', 'T1:1:1:1'), ('좌측 앞타이어 미디엄 100%로 교체', 'T1:1:1:1'), ('타이어 4개 교체 연료 100%', 'F1:100% T1:15:-1:0')]
for t, s in EXTRA: put(t, s, 'p')
# 앞뒤에 군말을 붙이거나 띄어쓰기를 없앤 말
base = [(t, v) for t, v in out.items() if v[1] != '-' and not t[0].isascii()]
PRE = ['이번 피트에서 ', '다음 피트 때 ', '음 ', '저기 ', '박스 박스 ', '피트인 하면 ', '아 그리고 ', '자 ', '피트 들어가면 ']
SUF = [' 부탁해', ' 부탁합니다', ' 오케이', ' 알겠지', ' 해주세요', ' 좀', ' 빨리', ' 확인']
for t, (m, w) in R.sample(base, 500):
    put(R.choice(PRE) + t, w, m)
for t, (m, w) in R.sample(base, 400):
    put(t + R.choice(SUF), w, m)
for t, (m, w) in R.sample(base, 300):
    if ' 타이어하고 ' in t or '랑 ' in t or '그리고' in t or ',' in t: continue
    put(t.replace(' ', ''), w, 'p')

print('# 피트 명령 말투 시험 문장. gen_phrases.py가 만든 파일이다. 줄 형식: mode\\t문장\\t기대 결과')
for text, (mode, want) in out.items():
    want = want.replace('{c}', '12' if any(w in text for w in ['후방', '리어', '뒷', 'rear']) else '15'); print('%s\t%s\t%s' % (mode, text, want))

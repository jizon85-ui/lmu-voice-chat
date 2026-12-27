# LMU Voice Chat

Le Mans Ultimate에서 버튼을 누르고 말하면, 영어 채팅 문장으로 바꿔서 확인을 받은 뒤 게임 채팅으로 보내 주는 Windows 앱입니다.

- 한국어로 말하면 영어로 번역하고, 영어로 말하면 영어 그대로 보냅니다.
- 보내기 전에 화면 위 안내창과 음성으로 문장을 알려 주고, 버튼을 한 번 더 눌러야 전송합니다.
- 음성 인식과 번역은 Google Gemini가 맡습니다. 인터넷 없이 PC에서 직접 인식하는 방식(whisper.cpp)도 고를 수 있습니다.

## 포스피드백을 건드리지 않습니다

컨트롤러를 직접 열지 않습니다. Windows가 전달해 주는 입력 보고(Raw Input)를 읽기만 하고, 장치로는 아무것도 보내지 않습니다. 말하기 버튼을 키보드 키로 정하면 컨트롤러 입력은 아예 읽지 않습니다.

## 쓰는 법

1. `release/LMUVoiceChat.exe`를 원하는 폴더에 두고 실행합니다.
2. **키 만드는 곳**을 눌러 Google AI Studio에서 API 키를 만들고, 앱에 붙여 넣은 뒤 **저장**을 누릅니다. 키는 이 PC의 Windows 계정으로 암호화되어 `settings.ini`에 저장됩니다.
3. **버튼 변경**으로 말하기 버튼을 정합니다. 기본값은 vJoy Device의 39번 버튼입니다. **소리 출력**에서 헤드셋을 고르고 **소리 시험**으로 들리는지 확인합니다.
4. 버튼을 누른 채 말하고 떼거나, 짧게 눌렀다가 말한 뒤 다시 누릅니다.
5. 안내창에 뜬 문장이 맞으면 짧게 눌러 전송합니다. 길게 누르거나 기다리면 취소됩니다.

채팅은 게임이 PC 안에서 여는 주소(`http://127.0.0.1:6397/rest/chat/`)로 보내므로, 키 입력을 흉내 내지 않습니다.

## 자동 업데이트

앱을 켤 때, 그리고 켜져 있는 동안 10분마다 이 저장소의 `release/version.txt`를 확인하고, 새 버전이 있으면 `release/LMUVoiceChat.exe`를 받아 SHA-256을 검증한 뒤 교체하고 다시 켭니다. 켜져 있는 동안 찾은 새 버전은 창 위쪽의 업데이트 버튼으로 알리고, 버튼을 누르면 설치합니다. `settings.ini`에 `update=0`을 적으면 끕니다.

새 버전을 낼 때는 `src/main.cpp`의 `APP_VERSION`을 올려 빌드하고, exe와 `version.txt`(`버전 SHA256`)를 함께 올립니다.

## 빌드

Linux에서 mingw-w64로 빌드합니다. whisper.cpp v1.9.6에 `src/patches/whisper-v1.9.6.patch`를 적용해 정적 라이브러리로 만든 다음 `src/build.sh`를 실행합니다.

## 사용한 오픈 소스

- [whisper.cpp](https://github.com/ggml-org/whisper.cpp) (MIT)
- [Silero VAD](https://github.com/snakers4/silero-vad) 모델 (MIT)

## GPT로 쓰기 (ChatGPT 구독 로그인)

"사용할 AI"에서 **GPT: ChatGPT 구독 로그인**을 고르고 **로그인**을 누르면 브라우저에서 ChatGPT 계정으로 로그인합니다. API 키는 필요 없습니다.

- ChatGPT Plus나 Pro 요금제에서만 됩니다. 사용량은 구독 한도에서 차감됩니다.
- 이 방식은 음성을 받지 않습니다. 그래서 말은 PC에서 글로 바꾸고(처음에 인식 모델 547MB를 한 번 내려받음), GPT는 채팅 문장으로 다듬고 번역하는 일만 합니다. 제미나이보다 조금 느릴 수 있습니다.
- 로그인 정보는 Windows 계정으로 암호화해서 `settings.ini`에만 저장합니다. **로그아웃**을 누르면 지워집니다.

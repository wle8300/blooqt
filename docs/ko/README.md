<div align="center">

# ![blooqt](../blooqt.svg)

**QML 없이 Blood로 Qt Quick 인터페이스를 만드세요.**

[쇼케이스 체험](#showcase) · [앱 만들기](#first-app) · [로컬 검증](#checks) · [라이선스](#licensing)

[English](../../README.md) | [العربية](../ar/README.md) | [বাংলা](../bn/README.md) | [Deutsch](../de/README.md) | [Español](../es/README.md) | [Français](../fr/README.md) | [हिन्दी](../hi/README.md)<br>
[Bahasa&nbsp;Indonesia](../id/README.md) | [日本語](../ja/README.md) | [**한국어**](README.md) | [Português&nbsp;do&nbsp;Brasil](../pt-BR/README.md) | [Русский](../ru/README.md) | [简体中文](../zh-Hans/README.md)

</div>

---

[Blood](https://blood-lang.org/)로 터치, 키보드, 마우스 입력을 지원하는 인터페이스를 만들고 Qt Quick으로 렌더링합니다. 상태, 뷰, 레이아웃, 입력, 전환 효과는 Blood로 정의합니다. C++17로 구현한 호스트가 그리기 명령을 Qt 장면 그래프에 전달합니다.

**11단계 개발자 프리뷰** · Apple Silicon · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

Ubuntu 24.04 x86-64와 macOS에서는 [CMake 빌드 가이드](../phase11.md)를 참고하세요. 아래의 실행 도구와 갤러리는 macOS용입니다.

[앱 20개 모두 보기](../../showcase/README.md) · [사용 방법 동영상 보기](../../showcase/media/tour.mp4) · [프레임워크 가이드 읽기](../../GUIDE.md) · [벤치마크 살펴보기](../../bench/README.md) · [로드맵(영문)](../../ROADMAP.md) · [언어](../languages.md)

[![차량 공조 제어판, 오실로스코프, 픽셀 아트 편집기, 조명 제어판, 무인 발권기 등 앱 20개의 화면](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

<a name="showcase"></a>

## 쇼케이스 사용해 보기

먼저 Apple 명령줄 도구를 설치하세요. 초기 설정 스크립트가 Blood와 Qt 도구 모음을 로컬 캐시에 다운로드하고 검증합니다. 선택한 앱을 처음 실행할 때 런처가 해당 앱을 빌드합니다.

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

앱을 선택하고 **Present** 버튼을 탭하세요. 화면 상단 가장자리에서 아래로 쓸어내리면 제어 메뉴가 나타납니다. 라이브러리로 돌아가려면 Escape 키를 누르세요. Room lighting을 바로 열려면 `./Run.command --present 12`를 실행하세요.

앱은 로컬 데이터를 사용합니다. 예를 들어 평면도에서 주방 조명을 조절하거나, 카페에서 주문 옵션을 바꾸거나, 영화관 좌석을 예약할 수 있습니다. 쇼케이스는 하드웨어 동작과 거래를 시뮬레이션합니다. 지금까지는 Apple Silicon이 탑재된 Mac의 macOS 환경에서 테스트했습니다.

<a name="first-app"></a>

## 첫 앱 빌드하기

저장소 루트 디렉터리에서 시작하세요. 프레임워크와 쇼케이스는 서로 다른 Blood 워크스페이스에 있으며 각각 별도의 빌드 캐시를 사용합니다. 현재 루트 워크스페이스는 11단계 버전을 사용합니다. 저장소에 포함된 측정 데이터는 7단계와 8단계의 Cabin 성능을 비교한 결과입니다. 쇼케이스에는 벡터 그래픽, 제스처 처리, 세션 데이터 저장 기능이 추가되어 있습니다.

```sh
./bootstrap.sh
./build.sh counter --dev
```

[카운터 코드](../../examples/counter/app.blood)를 수정하고 저장해 핫 리로드를 시험해 보세요. 다이얼 연동, 레이아웃 재사용, 전환 효과는 [Cabin](../../cabin/app.blood)에서, 사용자가 직접 조작할 수 있는 파형은 [Signal Studio](../../examples/gallery/app.blood)에서 확인할 수 있습니다.

`./build.sh preferences --dev` 명령으로 독립 실행형 예제 [Preferences](../../examples/preferences/app.blood)를 시작하세요. 프로필 목록을 스크롤하거나 **Studio** 를 검색하세요. 해당 프로필을 선택하고 음량 슬라이더를 클릭한 뒤 방향키로 음량을 조절하세요. 슬라이더를 마우스 오른쪽 버튼으로 클릭하고 **Restore defaults** 를 선택하세요. Tab과 Shift+Tab으로 컨트롤 사이를 이동할 수 있습니다.

오프스크린 테스트에서는 Qt 접근성 인터페이스를 통해 각 컨트롤의 이름, 값, 동작을 확인합니다. VoiceOver와 같은 운영체제 내장 화면 읽기 프로그램을 사용한 검증은 아직 진행하지 않았습니다.

<a name="checks"></a>

## 로컬에서 검증하기

저장소 루트에서 Cabin과 Preferences의 Blood 네이티브 테스트와 Qt 오프스크린 검사를 실행한 다음, 저장소에 포함된 측정 데이터로 보고서를 다시 생성하세요.

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

[7단계와 8단계 비교 보고서](../benchmark/pooled.md)는 Apple M1에서 두 차례에 걸쳐 빌드별로 총 39,168개의 애니메이션 프레임을 측정한 결과를 담고 있습니다. [측정 방법과 한계](../../bench/README.md)에서는 GPU 지연 시간 분포의 상위 구간, 픽셀 단위 비교, 실행마다 나타나는 편차를 설명합니다. 쇼케이스 초기 설정을 마친 뒤 모든 작업 흐름을 테스트하는 스크립트 `./tests/rehearse.sh`를 `showcase/` 디렉터리에서 실행하세요. 이 테스트에는 Metal 접근 권한이 필요합니다.

<a name="licensing"></a>

## 라이선스

blooqt에서 자체 개발한 코드와 작성한 문서에는 [MIT 라이선스](../../LICENSE)가 적용됩니다. Blood, Qt 및 기타 서드 파티 구성 요소에는 각각의 기존 라이선스가 적용됩니다. [서드 파티 고지 사항](../../notices/)을 참고하세요.

<!-- README.md sha256 6dd4996f633446c43d2123837cd7c2e342299214c49374b3a4f812fb52544819 -->

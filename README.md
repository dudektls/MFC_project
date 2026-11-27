# MFC 쇼핑몰 — VS2022 팀 프로젝트

**C++17 / MFC / Windows 파일 입출력**으로 구현한 데스크톱 쇼핑몰입니다. 계획 발표의 회원가입·로그인, 상품 검색, 사용자별 장바구니, 주문 및 파일 기반 구매 이력을 구현했습니다. 별도 DB 서버나 외부 패키지 설치는 필요하지 않습니다.

> 발표 자료의 ‘일정 관리’는 팀 개발 일정 관리입니다. 프로그램 안의 달력/일정 기능은 구현 범위에 포함하지 않습니다.

## 1. 실행 방법

### 필요한 개발 환경

- Windows 10/11 및 Visual Studio 2022
- **C++를 사용한 데스크톱 개발** 워크로드
- **최신 v143 빌드 도구용 C++ MFC(x86 및 x64)** 개별 구성 요소
- Windows 10/11 SDK

[`.vsconfig`](.vsconfig)에 필요한 VS 구성 요소가 있습니다. `MSB8041`이나 `afxwin.h` 오류가 나면 Visual Studio Installer → 수정 → 개별 구성 요소 → `MFC`를 검색해 설치하세요.

```powershell
git clone https://github.com/dudektls/MFC_project.git
cd MFC_project
```

1. 루트의 **`ShoppingMall.sln`**을 VS2022로 엽니다.
2. **Debug / x64** 선택 → **Ctrl+Shift+B**로 빌드합니다.
3. **F5** 또는 **Ctrl+F5**로 실행합니다.
4. 처음 실행했다면 **회원가입**으로 계정을 만듭니다. 가입 완료 후 바로 로그인됩니다.

| 구성 | 실행 파일 |
| --- | --- |
| Debug / x64 | `bin/x64/Debug/ShoppingMall.exe` |
| Release / x64 | `bin/x64/Release/ShoppingMall.exe` |

**기존 `student / 1234` 고정 계정과 예시 장바구니는 제거했습니다.** 새 앱은 빈 장바구니로 시작하고, 가입한 계정으로 이용합니다. 재실행 시 자동 로그인하지 않으며 로그인하면 본인 장바구니와 구매 이력이 복원됩니다.

## 2. 발표 계획과 구현 결과

| 발표 기능 | 구현 내용 |
| --- | --- |
| 회원가입·로그인 | 아이디 중복 검사, 비밀번호 확인, 회원정보 파일 저장/불러오기, 로그인·로그아웃 |
| 사용자 구분 | 현재 사용자 표시, 계정별 장바구니 및 주문 조회 분리 |
| 상품 검색 | 콤보박스 카테고리 + 상품명 부분 검색, 검색창 Enter, 상품명·가격·재고 표시 |
| 장바구니 | 여러 상품 담기, 동일 상품 수량 합산, 선택 삭제, 수량 편집/스핀 변경 즉시 합계 계산 및 저장 |
| 주문 | 확인/취소, 전체 항목 재고 검사, 주문 확정 후 재고 차감과 장바구니 비우기 |
| 주문내역 | UTF-8 텍스트 파일 저장, 재실행 후 본인 구매 이력, 최신 주문 우선 표시, 주문별 상세 조회 |
| Windows 화면 | 창 크기 조절, 시작 시 시스템 DPI 반영 |

### 회원 규칙

- 아이디: 영문·숫자·밑줄 **3~24자**, 대소문자를 구분하지 않고 소문자로 저장
- 비밀번호: **8~64자**, 비밀번호 확인 일치 필수
- 비밀번호는 원문 대신 **PBKDF2-HMAC-SHA256 / 600,000회 / 무작위 16바이트 솔트 / 32바이트 해시**로 저장
- 장바구니 변경, 주문, 주문내역은 로그인 후 사용
- 회원가입 성공 후 자동 로그인, 로그아웃하면 화면에서 해당 계정의 장바구니/주문 숨김

### 초기 상품

| ID | 카테고리 | 상품 | 가격 | 최초 재고 |
| --- | --- | --- | --- | --- |
| 1 | 전자기기 | 무선 이어폰 | 59,000원 | 12 |
| 2 | 의류 | 후드 티셔츠 | 39,000원 | 30 |
| 3 | 생활용품 | 텀블러 | 15,000원 | 45 |

재고는 로컬 앱의 모든 회원이 공유합니다. 장바구니에 담을 때는 예약하지 않고, 주문 확정 시 다시 검증한 뒤 차감합니다. 다른 계정의 구매로 재고가 부족해진 장바구니는 수량을 줄이거나 항목을 삭제해야 주문할 수 있습니다.

### 수량 입력 방식

- **왼쪽 상품 선택:** 하단 수량은 새로 담을 수량입니다.
- **오른쪽 장바구니 선택:** 해당 상품의 현재 수량을 보여 주며 입력/스핀 변경 즉시 합계와 파일에 반영합니다.
- 빈 값·0·재고 초과 등의 입력은 기존 수량을 유지하고 상태 안내를 표시합니다. 잘못된 입력이 남아 있으면 주문을 막습니다.
- **수량 변경** 버튼도 유지했으며, 명시적으로 적용하거나 입력 오류를 확인할 때 사용할 수 있습니다.

## 3. 파일 저장 위치와 동작

기본 저장 폴더:

```text
%LOCALAPPDATA%\MfcShoppingMall\
├─ members.txt   # 회원 ID, 솔트, 비밀번호 해시
├─ orders.txt    # 다음 주문번호, 재고, 계정별 장바구니, 모든 주문/상세
└─ shop.lock     # 같은 데이터 폴더의 중복 실행 방지용 잠금
```

파일 탐색기 주소창에 `%LOCALAPPDATA%\MfcShoppingMall`을 입력하면 개발·점검용으로 확인할 수 있습니다. 앱은 자동 저장하며 사용자가 저장 폴더를 직접 선택할 필요는 없습니다. 소스·실행 파일 위치와 분리된 Windows 사용자 데이터 폴더이므로 실행 위치를 바꿔도 데이터가 유지됩니다. 서로 다른 Windows 사용자 프로필/PC의 데이터는 별개입니다.

- `members.txt`: `MFC_SHOP_MEMBERS_V1` 헤더와 회원 레코드
- `orders.txt`: `MFC_SHOP_ORDERS_V1` 헤더, `NEXT_ID`, `STOCK`, `CARTS`, `ORDERS`, `ORDER`, `LINE` 레코드
- 파일은 UTF-8 텍스트입니다. 주문 항목은 **주문 당시 상품명·가격·수량**을 보존합니다.
- 주문번호는 모든 계정에서 중복 없이 증가하고 재실행 후 이어집니다.
- 회원가입/장바구니 변경/주문 시 즉시 저장합니다. 종료 시에만 저장하는 구조가 아닙니다.
- 임시 `.tmp` 파일에 기록·flush 후 원본을 교체합니다. 주문·재고·장바구니는 하나의 파일에 함께 기록한 뒤 메모리 상태를 적용합니다.
- 파일 쓰기/교체 실패 시 성공으로 표시하지 않고 기존 메모리와 원본 파일을 유지합니다.
- 손상되거나 누락된 기존 파일은 임의로 초기화하지 않고 오류를 알린 뒤 실행을 중단합니다.
- 같은 폴더를 사용하는 앱은 하나만 실행할 수 있습니다. 파일 잠금은 앱 종료 시 해제됩니다.
- 파일당 최대 16MB, 회원/주문 각 10,000건을 검사합니다. 현재 과제용 상품 카탈로그는 코드의 3개 상품입니다.

백업은 앱을 종료한 뒤 `members.txt`와 `orders.txt`를 **함께** 복사하세요. 파일 형식/값을 직접 수정하면 읽기 오류가 발생할 수 있습니다. 초기 상태로 시연하려면 앱을 종료하고 기존 데이터 폴더 이름을 바꿔 백업한 뒤 다시 실행하세요.

이 앱은 한 PC의 로컬 파일을 이용하는 수업 프로젝트입니다. 앱 안의 계정 분리를 제공하지만 파일에 직접 접근할 권한이 있는 사람의 수정까지 막는 중앙 서버 인증 시스템은 아닙니다. 실제 결제·배송·여러 PC의 공유 재고는 포함하지 않습니다.

## 4. 코드 구조와 인수인계

```text
MFC_project/
├─ ShoppingMall.sln
├─ .vsconfig
├─ ShoppingMall/
│  ├─ ShoppingMall.cpp             # 앱 진입점
│  ├─ ShoppingMallDlg.h/.cpp       # 메인 화면, 이벤트, 수량 즉시 갱신
│  ├─ MembershipDlg.h/.cpp         # 회원가입·로그인 대화상자
│  ├─ OrdersDlg.h                  # 주문 목록·상세 대화상자 (자체 주문 데이터 보유)
│  ├─ ShopStore.h/.cpp             # 계정·장바구니·검색·주문 업무 로직
│  ├─ FileStorage.h/.cpp           # 텍스트 파서, 파일 잠금, 저장·불러오기
│  ├─ PasswordHash.h/.cpp          # Windows CNG 비밀번호 해시, UTF-8 변환
│  ├─ ShoppingMall.rc / resource.h # 대화상자 리소스·컨트롤 ID
│  ├─ ShoppingMall.vcxproj         # C++17, v143, Unicode, 정적 MFC
│  └─ app.manifest                 # 시스템 DPI, 일반 사용자 실행
├─ tests/
│  ├─ ShopStoreTests.cpp           # 업무 로직·파일·실패 복구 테스트
│  └─ MfcUiTests.cpp               # 실제 MFC 대화상자/컨트롤 통합 테스트
├─ test-core.cmd
└─ test-ui.cmd
```

| 수정할 내용 | 위치 |
| --- | --- |
| 상품명·가격·최초 재고 | `ShopStore::ShopStore()` |
| 회원 규칙·로그인 | `ShopStore::Register()`, `Login()`, `MembershipDlg.*` |
| 계정별 장바구니·주문 | `ShopStore::Cart()`, `Orders()`, `m_currentUser` |
| 주문 원자적 상태 변경 | `ShopStore::PlaceOrder()`, `CommitShopping()` |
| 파일 형식·검증·저장 실패 처리 | `FileStorage.cpp` |
| 비밀번호 해시 | `PasswordHash.cpp` (Windows 내장 CNG 사용, `bcrypt.lib`) |
| 수량 이벤트·담기/편집 모드 | `OnQuantityEdited()`, `SetQuantity()`, `OnProductSelection()`, `OnProductClicked()` |
| 메인 컨트롤 위치 | `Layout()` (1152×672 기준 좌표) |
| 회원가입·로그인 리소스 | `IDD_REGISTER_DIALOG`, `IDD_LOGIN_DIALOG` |

`ShopStore::Orders()`는 현재 사용자 주문의 복사본만 반환합니다. 주문내역 창도 이를 자체 보유하므로 임시 벡터 참조가 남지 않습니다. UI가 전체 회원/주문 상태를 직접 수정하지 않도록 업무 로직 API를 통해 변경하세요.

저장 파일 형식을 바꾸면 버전 헤더와 읽기 코드, 테스트를 같이 수정하세요. 과거 사용자 데이터가 있는 상태에서는 형식 변경에 맞는 마이그레이션을 먼저 설계해야 합니다. 상품 ID/카탈로그 변경도 저장 데이터와의 호환성을 함께 검토해야 합니다.

## 5. 테스트

### 업무 로직·저장 테스트

```powershell
.\test-core.cmd
```

회원 입력/중복/비밀번호 검사, 계정 간 장바구니·주문 분리, 검색/재고/합계, 파일 재열기, 주문번호 유지, 한글 경로/상품명, 원문 암호 미저장, 서로 다른 솔트, 파일 잠금, 저장 실패 시 상태 보존, 잘못된 UTF-8, 손상·잘림·누락 파일 보존을 검사합니다. Python `hashlib`로 별도 계산한 PBKDF2 검증 벡터도 포함합니다. Python은 테스트 실행에 필요하지 않습니다.

### 네이티브 MFC 대화상자 통합 테스트

```powershell
.\test-ui.cmd
```

MFC가 설치된 VS 개발 환경에서 실행합니다. 자체 테스트 계정과 `test-output/ui/ui-tests-*` 폴더를 사용하며 실제 사용자 데이터/계정을 조작하지 않습니다. 회원가입·로그인 대화상자, 버튼 연결, 수량 편집/스핀, 주문 취소·확정, 재고/합계 갱신, 주문 상세 선택, 로그아웃, 재실행 후 복원을 검사합니다. 확인 메시지의 예/아니요 응답은 테스트 앱 내부에서만 제공하며 일반 실행 파일에는 포함되지 않습니다.

테스트 결과는 콘솔에 출력되고, UI 결과는 `test-output/ui/ui-tests-result.txt`에도 기록됩니다. 실패 분석을 위해 테스트 파일을 보존하며 이 폴더는 Git에서 제외합니다. 일반 VS2022 환경에서 실행하세요. 제한된 샌드박스에서는 PDB 서비스 접근 때문에 `LNK1101`이 발생할 수 있습니다.

### 검증 기록 (2026-11-27)

- **업무 로직·파일 저장 140개 검사 통과** (`test-core.cmd`)
- **네이티브 MFC 대화상자 57개 통합 검사 통과** (`test-ui.cmd`)
- **VS2022 x64 Debug / Release 전체 빌드 성공**
- 한 사용자 복수 주문의 최신/과거 상세 전환, 카테고리 알림 연결, 920×600 창의 주요 컨트롤 경계 검사 통과
- 리소스 컴파일, 프로젝트 소스 경로·리소스 ID·Git 공백 오류 검사 통과
- 일반 Release 실행 파일을 직접 열어 최초 회원가입 안내·빈 장바구니·상품 3개 표시 확인

## 6. 팀의 최종 확인 항목

발표한 기능은 구현했고 자동 테스트를 제공합니다. 제출 전에는 팀원 PC에서도 아래 항목을 확인하세요.

- [ ] 새로 clone → VS2022 빌드 → 처음 회원가입부터 로그인·구매·재실행·이전 주문 조회까지 직접 시연
- [ ] 100%/125%/150% 화면 배율과 팀원 해상도에서 글자·버튼 잘림 확인
- [ ] 최종 화면 캡처, 발표 자료, 역할 분담/개발 일정 정리
- [ ] 시연용 계정/상품 수량을 정하고 회원별 장바구니와 주문 분리를 보여 줄 시나리오 준비

관리자 상품 편집, 주문 취소/환불, 비밀번호 재설정, 실제 결제·배송, 설치 프로그램, 온라인 서버 연동은 이번에 확정한 필수 범위에 포함하지 않았습니다. 추가한다면 별도 작업으로 합의하세요.

## 7. 팀 작업과 Git

```powershell
git switch main
git pull --ff-only
git switch -c feature/your-task
# 수정 후 test-core.cmd / test-ui.cmd / VS2022 빌드 확인
git add ShoppingMall tests README.md
git commit -m "feat: describe your change"
git push -u origin feature/your-task
```

소스/리소스/테스트/문서만 커밋합니다. `members.txt`, `orders.txt`, `.tmp`, `.vs`, `bin`, `obj`, `test-output`, 개인 `.user` 및 실행 파일은 제외합니다. `ShopStore.h`의 구조체/API와 파일 형식 변경은 담당자끼리 먼저 합의하고 작은 PR로 공유하세요.

공식 참고: [C++/MFC 설치](https://learn.microsoft.com/en-us/cpp/windows/walkthrough-deploying-a-visual-cpp-application-by-using-a-setup-project?view=msvc-170#to-install-c-and-mfc-in-visual-studio-2022), [Windows CNG PBKDF2](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcryptderivekeypbkdf2), [파일 교체 API](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexw)

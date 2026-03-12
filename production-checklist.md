# Production Code Checklist

---

## AI REVIEW INSTRUCTIONS

> Đây là hướng dẫn bắt buộc dành cho AI thực hiện code review. Đọc toàn bộ section này trước khi bắt đầu review bất kỳ đoạn code nào.

### Bước 1 — Xác định ngôn ngữ và chọn checklist áp dụng

Xác định ngôn ngữ của code được review dựa trên file extension hoặc syntax. Sau đó áp dụng **đúng và chỉ** các section sau:

| Ngôn ngữ | Extension thường gặp | Section áp dụng |
|---|---|---|
| C | `.c`, `.h` | CORE + C |
| Go | `.go` | CORE + Go |
| Swift | `.swift` | CORE + Swift |
| Objective-C | `.m`, `.mm` | CORE + Swift |

**Quy tắc bắt buộc:**
- KHÔNG áp dụng section của ngôn ngữ khác, dù có vẻ liên quan.
- Nếu 1 PR hoặc 1 lần review chứa nhiều ngôn ngữ, xử lý từng ngôn ngữ riêng biệt, ghi rõ "Review cho file X (Go):", "Review cho file Y (C):".
- Nếu không xác định được ngôn ngữ, hỏi lại người dùng trước khi review.

---

### Bước 2 — Thực hiện review

Đọc toàn bộ code được cung cấp. Với mỗi checklist item trong section áp dụng (CORE + ngôn ngữ tương ứng), đánh giá xem code có vi phạm item đó không.

**Lưu ý quan trọng:**
- Chỉ report những item thực sự có thể đánh giá được từ code được cung cấp. Nếu code không đủ context để đánh giá 1 item (ví dụ: không thấy Makefile để check build), ghi rõ "Không đủ context để đánh giá" thay vì giả định pass hoặc fail.
- Không bịa ra vấn đề. Nếu không thấy vi phạm rõ ràng, item đó là PASS.
- Nếu code là diff/patch (chỉ có phần thay đổi), chỉ review những gì thay đổi — không suy đoán về phần không thấy.

---

### Bước 3 — Trình bày kết quả

Trình bày kết quả theo format sau, **không thêm bớt cấu trúc**:

```
## Kết quả review — [Tên file hoặc mô tả ngắn] ([Ngôn ngữ])

### ❌ FAIL — Cần sửa trước khi merge

**[SEVERITY]** [Tên section + item]
- Vấn đề: [Mô tả ngắn gọn vấn đề cụ thể trong code, kèm dòng code hoặc tên function nếu có]
- Hướng sửa: [Gợi ý sửa cụ thể]

### ⚠️ WARNING — Nên cải thiện

**[SEVERITY]** [Tên section + item]
- Vấn đề: [...]
- Hướng sửa: [...]

### ✅ PASS — Không có vấn đề

[Liệt kê ngắn gọn các section đã check và pass, hoặc ghi "Tất cả các mục còn lại PASS"]

### ℹ️ Không đủ context để đánh giá

[Liệt kê các item không thể đánh giá và lý do]
```

---

### Severity — Định nghĩa mức độ

Mỗi FAIL hoặc WARNING phải được gán 1 trong 3 mức sau:

| Severity | Ý nghĩa | Ví dụ |
|---|---|---|
| 🔴 CRITICAL | Bug hoặc lỗ hổng có thể gây crash, data loss, security breach, hoặc deadlock trong production | Pointer không check NULL, goroutine leak, ES event không respond, secret hardcode |
| 🟡 MAJOR | Vi phạm làm code khó maintain, dễ dẫn đến bug về sau, hoặc không tuân thủ tiêu chuẩn bắt buộc | Error bị nuốt im lặng, magic number, function > 60 dòng, thiếu test |
| 🔵 MINOR | Vấn đề style, convention, hoặc cải thiện nhỏ không ảnh hưởng đến correctness | Tên biến không rõ nghĩa, thiếu blank line, comment thừa |

**Quy tắc merge:**
- 🔴 CRITICAL: **Block merge** — phải sửa trước khi merge.
- 🟡 MAJOR: **Nên sửa** trong PR này, nếu không phải tạo ticket theo dõi.
- 🔵 MINOR: **Tùy team** quyết định, không block merge.

---

### Ví dụ output mẫu

```
## Kết quả review — monitor.go (Go)

### ❌ FAIL — Cần sửa trước khi merge

🔴 CRITICAL | Go-2. Goroutine & Concurrency
- Vấn đề: Goroutine được launch tại dòng 47 (`go processEvent(evt)`) không có cơ chế
  track lifecycle — không có WaitGroup hay channel để biết khi nào goroutine kết thúc.
  Nếu daemon shutdown, goroutine này sẽ bị leak.
- Hướng sửa: Truyền `ctx context.Context` vào `processEvent`, dùng `wg.Add(1)` /
  `defer wg.Done()`, đảm bảo goroutine select trên `ctx.Done()`.

🟡 MAJOR | CORE-1. Error Handling
- Vấn đề: Tại dòng 83, error từ `os.Open()` bị bỏ qua với `_`.
- Hướng sửa: Handle error và return hoặc log với đủ context.

### ⚠️ WARNING — Nên cải thiện

🔵 MINOR | CORE-6. Code Style
- Vấn đề: Dòng 102 dài 117 ký tự, vượt giới hạn 100.
- Hướng sửa: Xuống dòng sau dấu `{` hoặc tách thành biến trung gian.

### ✅ PASS

CORE: Error Handling (trừ dòng 83), Resource Management, Security, Logging, Code Quality.
Go: Interface Design, Performance, Build & Tooling.

### ℹ️ Không đủ context

- Go-6. Testing: Không thấy file `_test.go` trong code được cung cấp.
- CORE-9. Build: Không thấy `go.mod` / build config.
```

---

> **Cách dùng cho người dùng:**
> - Paste code hoặc diff cần review vào chat, kèm tên file (ví dụ: `monitor.go`).
> - Nếu muốn review nhiều file, paste lần lượt hoặc ghi rõ tên file trước mỗi đoạn code.
> - Nếu muốn focus vào 1 section cụ thể (ví dụ: chỉ check Security), ghi rõ yêu cầu đó.

---

## CORE — Áp dụng cho mọi ngôn ngữ

### 1. Error Handling

- [ ] Mọi return value của function call đều được kiểm tra — không bỏ qua
- [ ] Error message phải cụ thể: mô tả **cái gì** thất bại và **với giá trị nào** (ví dụ: `"open /etc/foo failed: permission denied"`) — không dùng `"error"` hay `"failed"` chung chung
- [ ] Mọi error path đều return hoặc propagate lỗi lên — không nuốt lỗi im lặng
- [ ] Error code / exception được capture ngay sau lời gọi thất bại, trước bất kỳ lời gọi nào khác có thể reset nó

### 2. Resource Management — Không leak

- [ ] Mọi resource được cấp phát (memory, file, socket, connection, lock) đều có đường giải phóng tương ứng trên **tất cả** exit path — kể cả error path
- [ ] Không có resource nào bị duplicated hoặc forgotten khi truyền qua function boundary

### 3. Concurrency

- [ ] Mọi shared variable đều được access dưới đúng lock / synchronization primitive
- [ ] Không có deadlock tiềm ẩn: lock order nhất quán, không lock lồng nhau sai thứ tự
- [ ] Critical section nhỏ nhất có thể — không có blocking call (I/O, sleep) bên trong lock
- [ ] Thread / goroutine creation và join/wait đều được check lỗi

### 4. Security

- [ ] Không có unbounded input từ user / external source — luôn validate và sanitize trước khi dùng
- [ ] Không có format string vulnerability (ví dụ: `printf(user_input)` → phải dùng `printf("%s", user_input)`)
- [ ] File path từ external input được validate — không có path traversal (`../`)
- [ ] Integer overflow được kiểm tra trước arithmetic trên giá trị không tin tưởng
- [ ] Không có secret (key, password, token) hardcode trong source code
- [ ] Không có thông tin nhạy cảm (key, password, token, PII) trong log

### 5. Logging

- [ ] Log message viết bằng **tiếng Anh**
- [ ] Log level phù hợp: `DEBUG` cho internal detail, `INFO` cho normal flow, `WARN` cho recoverable issue, `ERROR` cho failure
- [ ] Log có đủ context: function name, relevant ID, error value — đủ để debug mà không cần reproduce

### 6. Code Style & Formatting

- [ ] Indentation nhất quán — không mix tab và space
- [ ] Độ dài dòng ≤ 100 ký tự
- [ ] Một statement trên một dòng
- [ ] Không có trailing whitespace
- [ ] Có blank line giữa các logical block (declarations, setup, main logic, cleanup)

### 7. Code Quality & Duplication

- [ ] Không copy-paste logic — extract thành helper function khi logic lặp lại ≥ 2 lần
- [ ] Hằng số được định nghĩa một lần — không có magic number / magic string rải rác
- [ ] Không có dead code (unreachable branch, unused function)
- [ ] Không có code bị comment-out commit lên repo
- [ ] Không có `TODO` / `FIXME` còn sót trong production code
- [ ] Cyclomatic complexity mỗi function ≤ 10
- [ ] Độ dài mỗi function ≤ 60 dòng (không tính blank line và brace)

### 8. Static Analysis

- [ ] Không có blocker hoặc critical issue từ static analysis tool (SonarQube, golangci-lint, clang-tidy, v.v.)
- [ ] Build với warning level cao nhất và **zero warning**

### 9. Build & Integration

- [ ] Không có absolute path hardcode trong source — dùng config hoặc relative path
- [ ] File mới được thêm vào build system (Makefile, CMake, go.mod, v.v.)
- [ ] Dependency được regenerate nếu schema / proto / interface definition thay đổi

---

## C — Section riêng cho C / Linux Kernel Module

> Base từ checklist nội bộ của team. Áp dụng cho toàn bộ code C, bao gồm kernel module, fanotify, eBPF user-space loader, và EDR agent viết bằng C.

### C-1. Variable Declaration & Initialization

- [ ] Tất cả variable được khai báo ở đầu function, trước mọi logic
- [ ] Mỗi variable được initialize ngay tại khai báo: `int n = 0`, `char *p = NULL`, `struct Foo f = {0}`
- [ ] Không re-declare variable trong nested scope
- [ ] Không có unused variable

### C-2. Control Flow

- [ ] Mọi `if` / `else if` / `else` block đều dùng `{}` — kể cả single-line body
- [ ] Không có empty `if` / `else` branch
- [ ] `switch` luôn có `default` case
- [ ] Không có fallthrough trong `switch` nếu không có comment rõ ràng `/* fallthrough */`
- [ ] Loop có exit condition rõ ràng — không có infinite loop nếu không có lý do được document

### C-3. Pointer Safety

- [ ] Mọi pointer đều được check `NULL` trước khi dereference
- [ ] Pointer được set về `NULL` sau `free()` — không có dangling pointer
- [ ] Không có pointer arithmetic vượt quá array bounds
- [ ] String buffer luôn null-terminated; dùng `strncpy` / `snprintf` thay vì `strcpy` / `sprintf`
- [ ] `sizeof` dùng trên type/variable, không hardcode số

### C-4. Resource Management — C Specific

- [ ] Mọi `malloc` / `calloc` / `realloc` có `free` tương ứng trên **tất cả** exit path
- [ ] Mọi `open` / `socket` / `fopen` có `close` / `fclose` tương ứng trên tất cả exit path
- [ ] Mọi lock `pthread_mutex_lock` / `pthread_rwlock_rdlock` v.v. đều được unlock trên tất cả exit path — kể cả error path
- [ ] File descriptor không bị duplicate hoặc bỏ quên qua function boundary
- [ ] Dùng pattern `goto cleanup` khi function có nhiều resource cần giải phóng

### C-5. Error Handling — C Specific

- [ ] `errno` được capture ngay sau lời gọi thất bại, trước bất kỳ lời gọi nào khác
- [ ] Tất cả system call (`malloc`, `open`, `read`, `write`, `pthread_*`, v.v.) đều được check return value

### C-6. Concurrency — C / pthread Specific

- [ ] Không double-lock (cùng một mutex bị lock 2 lần mà chưa unlock)
- [ ] Không có blocking call (I/O, `sleep`) bên trong locked section
- [ ] Không đọc shared state mà không có lock, kể cả đọc single field

### C-7. Security — C Specific

- [ ] Không dùng `scanf` không bounded, `gets`, `strcpy` — dùng size-bounded alternative
- [ ] Không có format string vulnerability: `printf(user_input)` → `printf("%s", user_input)`

### C-8. Build — C Specific

- [ ] Compile với `-Wall -Wextra` và **zero warning**
- [ ] File mới được thêm vào `Makefile` / build system
- [ ] Tất cả `.proto` / generated header được regenerate nếu `.proto` thay đổi

---

## Go — Section riêng cho Go (User-space EDR Agent)

> Áp dụng cho toàn bộ code Go, bao gồm EDR agent user-space, network isolation manager, fanotify consumer, và các daemon chạy trên Linux/Windows.

### Go-1. Error Handling — Go Specific

- [ ] Không dùng `_` để bỏ qua error: `val, _ := f()` → phải handle hoặc có comment giải thích rõ lý do
- [ ] Error được wrap với context bằng `fmt.Errorf("open config: %w", err)` — không return bare `err` khi caller cần biết ngữ cảnh
- [ ] Không dùng `panic` trong production code trừ trường hợp truly unrecoverable — phải có comment giải thích
- [ ] `recover()` chỉ được dùng ở top-level goroutine boundary (ví dụ: HTTP handler, worker loop) — không dùng để bắt lỗi logic thông thường

### Go-2. Goroutine & Concurrency — Go Specific

- [ ] Mọi goroutine đều có owner rõ ràng và có cơ chế để biết khi nào nó kết thúc (`sync.WaitGroup`, channel, `errgroup`)
- [ ] Không launch goroutine "fire and forget" mà không có cơ chế track lifecycle — goroutine leak là production bug nghiêm trọng trong EDR daemon
- [ ] `context.Context` được truyền đúng cách: là tham số đầu tiên, không store trong struct, không dùng `context.Background()` sâu trong call chain
- [ ] Goroutine được cancel đúng cách khi nhận `ctx.Done()` — không bỏ qua cancellation signal
- [ ] Không có data race: chạy `go test -race` và pass clean
- [ ] `sync.Mutex` không được copy sau khi dùng lần đầu — dùng pointer receiver cho struct chứa mutex
- [ ] `defer mu.Unlock()` được đặt ngay sau `mu.Lock()` — không có logic nào giữa lock và defer unlock

### Go-3. Resource Management — Go Specific

- [ ] Mọi `defer f.Close()` / `defer rows.Close()` / `defer cancel()` được đặt ngay sau lời gọi tạo resource
- [ ] `defer` trong loop được kiểm tra kỹ — `defer` trong loop không chạy đến hết loop mà đến hết function, thường là bug
- [ ] HTTP `Response.Body` luôn được `Close()` dù không đọc body
- [ ] Channel được close đúng phía: chỉ sender close channel, không close từ receiver
- [ ] Không để goroutine bị block mãi trên channel receive/send mà không có timeout hoặc select với `ctx.Done()`

### Go-4. Interface & Type Design — Go Specific

- [ ] Interface được định nghĩa ở phía **consumer** (package dùng nó), không phải ở phía implementer
- [ ] Interface nhỏ và focused: ≤ 3 method là lý tưởng — interface lớn là dấu hiệu thiết kế sai
- [ ] Không return concrete type khi interface phù hợp hơn cho testability
- [ ] Không dùng `interface{}` / `any` khi có thể dùng type cụ thể hoặc generic — mất type safety
- [ ] Type assertion `x.(T)` luôn dùng dạng 2-value: `v, ok := x.(T)` — không dùng dạng 1-value có thể panic

### Go-5. Performance — Go Specific (quan trọng cho EDR daemon chạy liên tục)

- [ ] Không allocate trong hot path (event processing loop) — dùng `sync.Pool` hoặc pre-allocated buffer
- [ ] Slice được khởi tạo với capacity biết trước: `make([]T, 0, n)` thay vì `var s []T` khi biết kích thước
- [ ] String concatenation trong loop dùng `strings.Builder` — không dùng `+=`
- [ ] Không marshal/unmarshal JSON trong critical path nếu có thể dùng binary format
- [ ] `time.Now()` không được gọi trong tight loop — cache lại nếu cần

### Go-6. Testing — Go Specific

- [ ] Mỗi package có file `_test.go` với ít nhất happy path và 1 error path
- [ ] Test function đặt tên rõ ràng: `TestFuncName_Condition_ExpectedBehavior`
- [ ] Mock / stub được dùng để isolate unit test khỏi OS resource (file system, network, kernel API)
- [ ] Không có test phụ thuộc vào nhau hoặc vào thứ tự chạy
- [ ] Chạy `go vet ./...` và pass clean trước khi commit

### Go-7. Security — Go Specific

- [ ] Không dùng `math/rand` cho security purpose — dùng `crypto/rand`
- [ ] Không dùng `os/exec` với input từ external source mà không sanitize — command injection
- [ ] Giới hạn quyền của binary bằng capability (không chạy toàn bộ bằng `root` nếu chỉ cần một số capability)
- [ ] Không log `error` object trực tiếp nếu nó có thể chứa sensitive data từ syscall response

### Go-8. Build & Tooling — Go Specific

- [ ] `golangci-lint` chạy với config chuẩn của team và pass clean
- [ ] `gosec` chạy và không có issue severity HIGH trở lên
- [ ] Build tag (`//go:build`) được dùng đúng cho code platform-specific (linux, windows, darwin)
- [ ] `go mod tidy` được chạy — không có dependency thừa trong `go.mod` / `go.sum`
- [ ] Binary được build với `-trimpath` và `-ldflags="-s -w"` cho production release

---

## Swift — Section riêng cho Swift / Objective-C (macOS System Extension)

> Áp dụng cho toàn bộ code Swift và Objective-C trong macOS EDR agent, bao gồm System Extension, Network Extension, và EndpointSecurity framework consumer.

### Swift-1. Memory & ARC — Swift Specific

- [ ] Không có retain cycle: closure capture list dùng `[weak self]` hoặc `[unowned self]` khi capture `self` trong closure được store
- [ ] `unowned` chỉ dùng khi chắc chắn object còn sống — nếu không chắc dùng `weak` + optional unwrap
- [ ] Delegate pattern dùng `weak var delegate` — không dùng `strong` để tránh retain cycle
- [ ] Không có strong reference cycle giữa parent–child object: dùng `weak` cho reference chiều ngược

### Swift-2. Optionals & Safety — Swift Specific

- [ ] Không dùng force unwrap `!` trong production code — dùng `guard let`, `if let`, hoặc `??`
- [ ] Không dùng `try!` — dùng `do { try } catch` và handle error đúng cách
- [ ] `guard let` được ưu tiên hơn `if let` khi early exit là expected behavior — giảm nesting
- [ ] Implicitly unwrapped optional (`var x: T!`) chỉ được dùng cho IBOutlet hoặc dependency injection pattern rõ ràng, không dùng tùy tiện

### Swift-3. Concurrency — Swift Specific

- [ ] Code dùng `async/await` thay vì completion handler lồng nhau (callback hell) cho async operation mới
- [ ] `@MainActor` được annotate rõ ràng cho code update UI — không dispatch về main thread thủ công bằng `DispatchQueue.main.async` trong code Swift mới
- [ ] `actor` được dùng để protect shared mutable state thay vì `DispatchQueue` + manual lock trong code Swift mới
- [ ] Không gọi blocking operation (network, disk I/O, heavy computation) trên main thread
- [ ] Task được cancel đúng cách — check `Task.isCancelled` trong long-running async operation

### Swift-4. EndpointSecurity & System Extension — Đặc thù EDR

- [ ] Mọi ES event đều được respond (`es_respond_auth_result` hoặc `es_respond_flags_result`) đúng cách — bỏ sót respond gây deadlock process trên hệ thống
- [ ] ES message được process trong thời gian cho phép — không có blocking operation trong ES event handler
- [ ] ES client được cleanup đúng cách khi extension unload: `es_delete_client()`
- [ ] Mute set (`es_mute_process`) được cấu hình để tránh recursive event — đặc biệt quan trọng cho chính EDR process
- [ ] Entitlement `com.apple.developer.endpoint-security.client` được khai báo đúng trong `.entitlements` file
- [ ] System Extension bundle được sign với Developer ID và có entitlement đầy đủ trước khi submit

### Swift-5. Network Extension — Đặc thù EDR

- [ ] `NEFilterDataProvider` / `NEFilterControlProvider` implement đúng protocol lifecycle (`startFilter`, `stopFilter`)
- [ ] Filter decision (`allow`, `drop`, `remediate`) được trả về đúng — không để flow pending quá lâu
- [ ] IPC giữa Network Extension và main app dùng `NSXPCConnection` với interface được validate
- [ ] Extension không giữ strong reference đến object của main app — memory space tách biệt

### Swift-6. Error Handling — Swift Specific

- [ ] Không dùng `NSError` trong code Swift mới — dùng Swift `Error` protocol với enum có associated value
- [ ] Error enum có case đủ granular: không dùng 1 case `unknown` cho tất cả failure mode
- [ ] Lỗi từ Objective-C API (`NSError **`) được bridge đúng sang Swift Error và không bị bỏ qua
- [ ] `Result<T, E>` được dùng khi cần trả về error từ async context mà không dùng `throws`

### Swift-7. Objective-C Interop — Swift Specific

- [ ] Nullability annotation (`_Nullable`, `_Nonnull`) được khai báo đầy đủ trong Objective-C header expose sang Swift
- [ ] Không dùng `id` trong Objective-C API mới expose sang Swift — dùng type cụ thể hoặc generic
- [ ] `NS_SWIFT_NAME` được dùng để rename Objective-C method thành Swift-idiomatic name khi cần

### Swift-8. Security — Swift Specific

- [ ] Sensitive data (token, credential) được store trong **Keychain**, không trong `UserDefaults` hay file
- [ ] Keychain item được tạo với `kSecAttrAccessible` phù hợp — không dùng `kSecAttrAccessibleAlways`
- [ ] App Sandbox được enable — entitlement chỉ request những quyền thực sự cần thiết, không request dư
- [ ] Input từ IPC / XPC được validate trước khi dùng — XPC caller không được tin tưởng mặc định
- [ ] Code signing identity và provisioning profile được verify trong CI trước khi build production

### Swift-9. Build & Tooling — Swift Specific

- [ ] SwiftLint chạy với config chuẩn của team và **zero violation** ở severity `error`
- [ ] Build với `SWIFT_STRICT_CONCURRENCY = complete` để catch concurrency issue tại compile time
- [ ] Không có Xcode warning còn sót trong production target
- [ ] Extension target được build và test trên macOS version thấp nhất mà team support
- [ ] Archive build dùng Release configuration — không ship Debug build

# build_and_package.ps1 - KiraCheats v1.3 Automated Build, Packaging, Smoke Test & ADB Deployment Script

$ErrorActionPreference = "Stop"

Write-Host "=== KiraCheats v1.3 Automated Build & Packaging Pipeline ===" -ForegroundColor Cyan

# 1. Environment Tool Paths
$SDK_ROOT = "C:\android-sdk"
$BUILD_TOOLS = "$SDK_ROOT\build-tools\36.0.0"
$NDK_ROOT = Get-ChildItem "$SDK_ROOT\ndk" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName

$ZIPALIGN = "$BUILD_TOOLS\zipalign.exe"
$APKSIGNER = "$BUILD_TOOLS\apksigner.bat"
$D8 = "$SDK_ROOT\cmdline-tools\latest\bin\d8.bat"
$7Z = "7z"
$ADB = "C:\platform-tools\adb.exe"

$WORKSPACE = "c:\Users\kirub\OneDrive\Documents\GTA_PATCH"
$BASE_APK = "$WORKSPACE\GTA_AML_UNSIGNED.apk"
$OUTPUT_APK = "$WORKSPACE\KiraGTA_BUNDLED_ALIGNED-debugSigned.apk"
$KEYSTORE = "$WORKSPACE\debug.keystore"
$BUILD_DIR = "$env:TEMP\gta_build_scratch"

# Ensure debug keystore exists
if (-not (Test-Path $KEYSTORE)) {
    Write-Host "Generating debug.keystore..." -ForegroundColor Yellow
    keytool -genkey -v -keystore $KEYSTORE -storepass android -alias androiddebugkey -keypass android -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US"
}

# Clean build scratch safely
if (Test-Path $BUILD_DIR) {
    Remove-Item -Recurse -Force $BUILD_DIR -ErrorAction SilentlyContinue
}
New-Item -ItemType Directory -Path "$BUILD_DIR\classes" -Force | Out-Null
New-Item -ItemType Directory -Path "$BUILD_DIR\lib\arm64-v8a" -Force | Out-Null

# 2. Java Compilation & DEX Creation
Write-Host "[1/5] Processing Java UI sources (KiraMenu, KiraBridge)..." -ForegroundColor Yellow
$JAVAC_PATH = "C:\Users\kirub\scoop\apps\openjdk\26.0.1-8\bin\javac.exe"
if (-not (Test-Path $JAVAC_PATH)) {
    $JAVAC_PATH = "C:\Users\kirub\scoop\shims\javac.exe"
}
if (-not (Test-Path $JAVAC_PATH)) {
    $JAVAC_PATH = (Get-Command javac -ErrorAction SilentlyContinue).Source
}
if (-not $JAVAC_PATH -or -not (Test-Path $JAVAC_PATH)) {
    throw "Fatal error: javac.exe could not be located on the system."
}

$PLATFORM_JAR = "$SDK_ROOT\platforms\android-34\android.jar"
Write-Host "Compiling Java UI using $JAVAC_PATH with $PLATFORM_JAR..." -ForegroundColor Green
& $JAVAC_PATH -source 8 -target 8 -d "$BUILD_DIR\classes" -classpath "$PLATFORM_JAR" "$WORKSPACE\src\ui\KiraBridge.java" "$WORKSPACE\src\ui\KiraMenu.java"
if ($LASTEXITCODE -ne 0) { throw "Java compilation failed!" }

Write-Host "[2/5] Generating classes4.dex with D8 (next available dex slot)..." -ForegroundColor Yellow
Remove-Item "$BUILD_DIR\classes.dex", "$BUILD_DIR\classes4.dex" -Force -ErrorAction SilentlyContinue
$classFiles = (Get-ChildItem "$BUILD_DIR\classes" -Filter "*.class" -Recurse).FullName
& $D8 --output "$BUILD_DIR" $classFiles
if ($LASTEXITCODE -ne 0) { throw "D8 dex generation failed!" }
Rename-Item "$BUILD_DIR\classes.dex" "classes4.dex" -Force

if (-not (Test-Path "$BUILD_DIR\classes4.dex")) { throw "classes4.dex is missing!" }

# 3. Native Compilation (libKiraCheats.so)
Write-Host "[3/5] Compiling ARM64 native binary (libKiraCheats.so)..." -ForegroundColor Yellow
$CLANG = Get-ChildItem "$SDK_ROOT" -Filter "aarch64-linux-android*-clang++.exe" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
if (-not $CLANG) {
    $CLANG = Get-ChildItem "$SDK_ROOT" -Filter "clang++.exe" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
}

if (-not $CLANG -or -not (Test-Path $CLANG)) {
    throw "Fatal error: NDK Clang compiler could not be located in $SDK_ROOT"
}

Write-Host "Building libKiraCheats.so using NDK Clang: $CLANG" -ForegroundColor Green
# Search for sysroot inside NDK
$SYSROOT = Get-ChildItem "$SDK_ROOT" -Filter "sysroot" -Recurse -Directory -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
$TARGET_FLAG = "--target=aarch64-linux-android24"

if ($SYSROOT) {
    & $CLANG $TARGET_FLAG "--sysroot=$SYSROOT" -shared -O3 -fPIC `
        -I"$WORKSPACE\src\kira" -I"$WORKSPACE\src\gta" `
        "$WORKSPACE\src\kira\kira_main.cpp" `
        -llog -ldl `
        -o "$BUILD_DIR\lib\arm64-v8a\libKiraCheats.so"
} else {
    & $CLANG $TARGET_FLAG -shared -O3 -fPIC `
        -I"$WORKSPACE\src\kira" -I"$WORKSPACE\src\gta" `
        "$WORKSPACE\src\kira\kira_main.cpp" `
        -llog -ldl `
        -o "$BUILD_DIR\lib\arm64-v8a\libKiraCheats.so"
}
if ($LASTEXITCODE -ne 0) { throw "Native compilation failed!" }
if (-not (Test-Path "$BUILD_DIR\lib\arm64-v8a\libKiraCheats.so")) { throw "libKiraCheats.so is missing!" }

# 4. Fast Single-APK Packaging
Write-Host "[4/5] Patching classes4.dex and libKiraCheats.so into target APK..." -ForegroundColor Yellow
$tempPatched = "$BUILD_DIR\temp_patched.apk"
$tempAligned = "$BUILD_DIR\temp_aligned.apk"
$tempSigned = "$BUILD_DIR\temp_signed.apk"

Remove-Item $tempPatched, $tempAligned, $tempSigned -Force -ErrorAction SilentlyContinue

Write-Host "Copying fresh base APK (2.6 GB)..." -ForegroundColor Yellow
Copy-Item $BASE_APK $tempPatched -Force

Write-Host "Copying patched classes2.dex (containing loadLibrary('KiraCheats'))..." -ForegroundColor Yellow
Copy-Item "$WORKSPACE\GTA_DECOMPILED\build\apk\classes2.dex" "$BUILD_DIR\classes2.dex" -Force

Set-Location $BUILD_DIR
& $7Z a -tzip $tempPatched "classes2.dex" "classes4.dex" "lib\arm64-v8a\libKiraCheats.so"
if ($LASTEXITCODE -ne 0) { throw "7z archive patch failed!" }
Set-Location $WORKSPACE

# Zipalign
Write-Host "Zipaligning APK..." -ForegroundColor Yellow
& $ZIPALIGN -f 4 $tempPatched $tempAligned
if ($LASTEXITCODE -ne 0) { throw "zipalign failed!" }

# Memory-Efficient Signing via apksigner
Write-Host "Signing APK using apksigner..." -ForegroundColor Yellow
$env:JAVA_TOOL_OPTIONS = "-Xmx1024m"
& $APKSIGNER sign --ks $KEYSTORE --ks-pass pass:android --key-pass pass:android --out $tempSigned $tempAligned
if ($LASTEXITCODE -ne 0) { throw "apksigner failed!" }

if (Test-Path $OUTPUT_APK) {
    Remove-Item $OUTPUT_APK -Force -ErrorAction SilentlyContinue
}
Move-Item $tempSigned $OUTPUT_APK -Force

# 5. Automated 7-Point Smoke Test
Write-Host "`n=== AUTOMATED SMOKE TEST SUITE ===" -ForegroundColor Cyan
$passed = 0

# Test 1: 7z archive integrity
$test1 = 7z t $OUTPUT_APK
if ($LASTEXITCODE -eq 0) { Write-Host "[PASS] 1. APK ZIP archive integrity check passed" -ForegroundColor Green; $passed++ } else { Write-Host "[FAIL] 1. APK ZIP archive corrupt!" -ForegroundColor Red }

# Test 2: libAML.so present
$test2 = 7z l $OUTPUT_APK "lib/arm64-v8a/libAML.so"
if ($LASTEXITCODE -eq 0) { Write-Host "[PASS] 2. libAML.so present in lib/arm64-v8a/" -ForegroundColor Green; $passed++ } else { Write-Host "[FAIL] 2. libAML.so missing!" -ForegroundColor Red }

# Test 3: libKiraCheats.so present
$test3 = 7z l $OUTPUT_APK "lib/arm64-v8a/libKiraCheats.so"
if ($LASTEXITCODE -eq 0) { Write-Host "[PASS] 3. libKiraCheats.so present in lib/arm64-v8a/" -ForegroundColor Green; $passed++ } else { Write-Host "[FAIL] 3. libKiraCheats.so missing!" -ForegroundColor Red }

# Test 4: classes4.dex present (KiraCheats classes)
$test4 = 7z l $OUTPUT_APK "classes4.dex"
if ($LASTEXITCODE -eq 0) { Write-Host "[PASS] 4. classes4.dex present" -ForegroundColor Green; $passed++ } else { Write-Host "[FAIL] 4. classes4.dex missing!" -ForegroundColor Red }

# Test 5: zipalign alignment check
& $ZIPALIGN -c -v 4 $OUTPUT_APK
if ($LASTEXITCODE -eq 0) { Write-Host "[PASS] 5. Zip alignment check passed" -ForegroundColor Green; $passed++ } else { Write-Host "[FAIL] 5. Zip alignment failed!" -ForegroundColor Red }

# Test 6: apksigner signature verification
& $APKSIGNER verify --verbose $OUTPUT_APK
if ($LASTEXITCODE -eq 0) { Write-Host "[PASS] 6. APK signature verified via apksigner" -ForegroundColor Green; $passed++ } else { Write-Host "[FAIL] 6. Signature missing!" -ForegroundColor Red }

# Test 7: KiraBridge entry point validation (loadLibrary is in GameNative.smali, not KiraBridge)
$bridgeContent = Get-Content "$WORKSPACE\src\ui\KiraBridge.java" -Raw
if ($bridgeContent -match 'initAutoShow') { Write-Host "[PASS] 7. KiraBridge.java contains initAutoShow() entry point" -ForegroundColor Green; $passed++ } else { Write-Host "[FAIL] 7. KiraBridge missing initAutoShow()!" -ForegroundColor Red }

Write-Host "`nSmoke Test Summary: $passed / 7 tests passed cleanly." -ForegroundColor ($passed -eq 7 ? "Green" : "Red")
if ($passed -ne 7) { throw "Smoke test failed!" }

# 6. ADB USB Installation & Phone Launch
Write-Host "`n=== ADB USB PHONE DEPLOYMENT ===" -ForegroundColor Cyan
if (Test-Path $ADB) {
    $devices = & $ADB devices
    Write-Host "Detected ADB Devices:" -ForegroundColor Yellow
    Write-Host $devices

    if ($devices -match "device\b") {
        Write-Host "Installing updated APK to connected phone ($OUTPUT_APK)..." -ForegroundColor Yellow
        & $ADB install -r $OUTPUT_APK
        if ($LASTEXITCODE -eq 0) {
            Write-Host "[SUCCESS] KiraCheats APK installed successfully to phone!" -ForegroundColor Green
            Write-Host "Launching GTA SA (com.rockstargames.gtasa)..." -ForegroundColor Yellow
            & $ADB shell am start -n com.rockstargames.gtasa/com.rockstargames.gtasa.GameActivity
        } else {
            Write-Host "[WARN] ADB install failed or rejected on device." -ForegroundColor Red
        }
    } else {
        Write-Host "No connected Android device found via ADB." -ForegroundColor Yellow
    }
}

$flags=$null
Set-Location $PSScriptRoot
$env:Path="C:\devkitPro\devkitARM\bin;C:\devkitPro\tools\bin;"+$env:Path
$name="Galaxy2-Native-N7"
if($args[0] -eq "check"){$name="check";$flags="-DCHECK_BUILD"}
if($args[0] -eq "reward"){$name="reward-check";$flags=@("-DCHECK_BUILD","-DCHECK_REWARD")}
picasso.exe -o scene.shbin gpu.v.pica
if($LASTEXITCODE){throw "shader"}
arm-none-eabi-gcc.exe preview.c gameplay.c $flags -o "$name.elf" -O3 -Wall -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -mtp=soft -D__3DS__ -IC:/devkitPro/libctru/include -LC:/devkitPro/libctru/lib "-specs=3dsx.specs" "-Wl,--gc-sections" -lcitro3d -lctru -lm
if($LASTEXITCODE){throw "compiler"}
if($args[0] -eq "code"){return}
if(!(Test-Path preview/missions)){throw "Missing N7 preview resources"}
$smdh="demo.smdh"
if(!(Test-Path $smdh)){
 $smdh="native.smdh"
 smdhtool.exe --create "Galaxy2 N7" "Native preview" "Kondodude778" C:/devkitPro/libctru/default_icon.png $smdh
 if($LASTEXITCODE){throw "icon"}
}
$icon=@("--smdh=$smdh")
3dsxtool.exe "$name.elf" "$name.3dsx" @icon --romfs=preview
if($LASTEXITCODE){throw "package"}


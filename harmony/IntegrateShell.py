"""Wire the game's owned files into a local DevEco export. No signing settings are read."""
from pathlib import Path
from shutil import copyfile
import argparse

def patch(file, changes):
    text=file.read_text(encoding="utf-8-sig")
    for before,after in changes:
        if after in text:continue
        if text.count(before)!=1:raise ValueError(f"Unexpected template in {file.name}: {before[:44]}")
        text=text.replace(before,after)
    file.write_bytes(text.encode('utf-8'))

def install(project,bundle="com.pastperihelion.firstlight"):
    base=Path(project).resolve()
    import json
    if json.loads((base/"AppScope/app.json5").read_text(encoding="utf-8-sig"))['app']['bundleName']!=bundle:
        raise ValueError("Use the local Past Perihelion project only")
    main=base/"entry/src/main"
    kit=Path(__file__).resolve().parent/"Native"
    # The game runtime is adjacent to libentry. Never embed the workstation's
    # absolute build directory in the loader search path.
    patch(main/"cpp/CMakeLists.txt",[
        ("add_library(entry SHARED napi_init.cpp)",
         "add_library(entry SHARED napi_init.cpp)\nset_target_properties(entry PROPERTIES SKIP_BUILD_RPATH TRUE)")
    ])
    for fn in ("StageFiles.hpp","CinemaBinding.inc"):
        copyfile(kit/fn,main/"cpp"/fn)
    copyfile(kit/"FlightLog.ets",main/"ets/pages/FlightLog.ets")
    copyfile(kit/"PrismFilm.ets",main/"ets/pages/PrismFilm.ets")
    copyfile(kit/"ColdCinema.ets",main/"ets/pages/ColdCinema.ets")
    patch(main/"cpp/napi_init.cpp", [
        ('#include <rawfile/raw_file_manager.h>','#include <rawfile/raw_file_manager.h>\n#include "StageFiles.hpp"'),
        ('EXTERN_C_START\nstatic napi_value Init(', '#include "CinemaBinding.inc"\nEXTERN_C_START\nstatic napi_value Init('),
        ('napi_property_descriptor Desc[] = {', '''napi_property_descriptor Desc[] = {
        { "filmRequest", nullptr, PPReadFilm, nullptr, nullptr, nullptr, napi_default, nullptr },
        { "filmNotify", nullptr, PPWriteFilm, nullptr, nullptr, nullptr, napi_default, nullptr },'''),
        ('if (!ExtractUeFiles())','if (!PPStorage::Install(GResourceManager, GFilesRoot))'),
        ('static bool ExtractUeFiles()', '[[maybe_unused]] static bool ExtractUeFiles()'),
        ('OhosBaseArgs(VariantFlags) + " " + VariantFlags','OhosBaseArgs(VariantFlags + " -no-onethread") + " -NoPak -norhithread -unattended -NoSplash " + VariantFlags')
    ])
    patch(main/"cpp/types/libentry/Index.d.ts", [
        ('declare const plugin: {','declare const plugin: {\n  filmRequest(): number;\n  filmNotify(ticket: number, event: number): void;')
    ])
    page=main/"ets/pages/Index.ets"
    if 'const filesRoot:' not in page.read_text('utf-8-sig'):raise ValueError("Unknown files root")
    import re
    text=page.read_text('utf-8-sig')
    # Keep one persistent sandbox across upgrades. A new build id replaces only
    # the cooked payload. No game saves, settings or certificates are included.
    text,count=re.subn(r'(const filesRoot: string = .{1,40}ctx\.)(?:cacheDir|filesDir)\}/[A-Za-z_0-9.-]+',
                       r'\g<1>filesDir}/perihelion',text)
    if count!=1:raise ValueError('Unexpected UE cache layout')
    # This export has just one onMouse handler. The desktop timestamp API
    # is unavailable on phones and tablets, so do not filter on that property.
    if 'lastMouseTimestamp' in text and text.count('.onMouse(')==1:
        text=text.replace('  private lastMouseTimestamp: number = -1;','')
        first=text.index('    // The same event can bubble from the XComponent')
        end=text.index('    this.lastMouseTimestamp = event.timestamp;',first)
        text=text[:first]+text[end+len('    this.lastMouseTimestamp = event.timestamp;'):]
    page.write_bytes(text.encode())
    patch(page,[
        ('const ctx = getContext(this) as common.UIAbilityContext;','const ctx = this.getUIContext().getHostContext() as common.UIAbilityContext;'),
        ("""    this.mainWindow = ctx.windowStage.getMainWindowSync();
    plugin.setWindowId(this.mainWindow.getWindowProperties().id);""","""    try {
      this.mainWindow = ctx.windowStage.getMainWindowSync();
      plugin.setWindowId(this.mainWindow.getWindowProperties().id);
    } catch (err) {
      AppStorage.setOrCreate<boolean>('ppLaunchFailed', true);
      hilog.error(DOMAIN, TAG, 'No main window, code %{public}s', JSON.stringify(err));
      return;
    }"""),
        ('import plugin, {',"""import { ColdCinema } from './ColdCinema';
import plugin, {"""),
        ('await plugin.setupAsync(commandLine);',"""await plugin.setupAsync(commandLine);
        AppStorage.setOrCreate<boolean>('ppSurfaceReady', true);"""),
        ("""hilog.error(DOMAIN, TAG, 'setupAsync failed:""","""AppStorage.setOrCreate<boolean>('ppLaunchFailed', true);
        hilog.error(DOMAIN, TAG, 'setupAsync failed:"""),
        ('.expandSafeArea([SafeAreaType.SYSTEM])\n    }\n    .width(','.expandSafeArea([SafeAreaType.SYSTEM])\n      ColdCinema()\n    }\n    .width(')
    ])
    patch(main/"ets/entryability/EntryAbility.ets",[
        ("""    windowStage.on('windowStageEvent', (data) => {
      plugin.sendWindowEvent(data);
    });""","""    try {
      windowStage.on('windowStageEvent', (data) => {
        plugin.sendWindowEvent(data);
      });
    } catch (err) {
      hilog.warn(DOMAIN, TAG, 'Window events unavailable, code %{public}s', JSON.stringify(err));
    }"""),
        ('onForeground(): void {',"""onForeground(): void {
    AppStorage.setOrCreate<boolean>('ppFront', true);"""),
        ('onBackground(): void {',"""onBackground(): void {
    AppStorage.setOrCreate<boolean>('ppFront', false);""")
    ])

if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument("project",type=Path)
    cli.add_argument('--bundle',default='com.pastperihelion.firstlight')
    args=cli.parse_args()
    install(args.project,args.bundle)
    print('Shell ready')

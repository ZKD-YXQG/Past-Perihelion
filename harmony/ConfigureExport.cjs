// Project metadata for a fresh DevEco export from panedioic/OHUnrealEngine.
// Run on a disposable project copy only. Signing belongs in the developer workspace.
const fs = require('node:fs');
const path = require('node:path');
const [project, dev, bundleName = 'com.pastperihelion.firstlight'] = process.argv.slice(2);
if (!/^[A-Za-z][A-Za-z0-9_]*(\.[A-Za-z0-9_]+)+$/.test(bundleName)) throw Error('Invalid bundle name');
const JSON5 = require(path.join(dev, 'tools/hvigor/hvigor-ohos-plugin/node_modules/json5'));
const load = name => JSON5.parse(fs.readFileSync(path.join(project, name), 'utf8').replace(/^\ufeff/, ''));
const save = (name, data) => fs.writeFileSync(path.join(project, name), JSON.stringify(data, null, 2) + '\n');
const build = load('build-profile.json5');
if (build.app.signingConfigs?.length || fs.existsSync(path.join(project, 'local.properties')))
  throw Error('Expected a fresh unsigned export');
if (build.app.products.length !== 1 || build.app.products[0].name !== 'default')
  throw Error('Expected the default single-product template');
delete build.app.products[0].signingConfig;
build.app.products[0].buildOption.nativeCompiler = 'Original';
save('build-profile.json5', build);
const app = load('AppScope/app.json5');
Object.assign(app.app, {
  bundleName, vendor: 'ZKD-YXQG', versionName: '0.1.0',
  versionCode: 10, icon: '$media:perihelion', label: '$string:app_name'
});
delete app.app.buildVersion;
save('AppScope/app.json5', app);
const moduleFile = 'entry/src/main/module.json5';
const info = load(moduleFile);
if (info.module.abilities.length !== 1 || info.module.abilities[0].name !== 'EntryAbility')
  throw Error('Expected a single EntryAbility');
delete info.module.requestPermissions;
delete info.module.extensionAbilities;
info.module.deviceTypes = ['phone', 'tablet'];
Object.assign(info.module.abilities[0], {
  icon: '$media:perihelion', startWindowIcon: '$media:perihelion', orientation: 'landscape'
});
save(moduleFile, info);
const strings = {
  app_name: '近日点之后', module_desc: '近日点之后 · 赤道航线',
  EntryAbility_desc: '从休眠舱醒来，修复星舰的应急电路。', EntryAbility_label: '近日点之后'
};
for (const base of ['AppScope/resources/base', 'entry/src/main/resources/base']) {
  const resource = base + '/element/string.json';
  const values = load(resource);
  for (const item of values.string) if (Object.hasOwn(strings, item.name)) item.value = strings[item.name];
  save(resource, values);
  const english = {
    app_name: 'Past Perihelion', module_desc: 'Past Perihelion · Equator',
    EntryAbility_desc: 'Wake from stasis and restore emergency power.', EntryAbility_label: 'Past Perihelion'
  };
  const translated = values.string.filter(item => Object.hasOwn(english, item.name))
     .map(item => ({name: item.name, value: english[item.name]}));
  const localized = base.replace('/base', '/en') + '/element/string.json';
  fs.mkdirSync(path.dirname(path.join(project,localized)), {recursive:true});
  if (translated.length) save(localized, {string: translated});
  fs.copyFileSync(path.join(__dirname, 'store/Perihelion.png'), path.join(project, base, 'media/perihelion.png'));
}
const root = load('oh-package.json5');
root.description = '近日点之后';
// AppScope owns the public 0.x version. Keep OHPM package revisions separate.
// The local Hvigor plugin requires a nonzero major for the entry module.
root.version = '1.0.0';
root.devDependencies = {};
save('oh-package.json5', root);
const ep = load('entry/oh-package.json5');
Object.assign(ep, {version:'1.0.0',description:'Past Perihelion',author:'ZKD-YXQG'});
save('entry/oh-package.json5', ep);
const entry = load('entry/build-profile.json5');
const release = entry.buildOptionSet.find(v => v.name === 'release');
release.nativeLib.debugSymbol.strip = true;
save('entry/build-profile.json5', entry);
const file = path.join(project, 'entry/src/main/ets/pages/Index.ets');
const page = fs.readFileSync(file,'utf8').replace(/private inputDiagnostics: boolean = true/g,'private inputDiagnostics: boolean = false');
fs.writeFileSync(file, page.replace(/const commandLine: string = AppStorage\.get<string>\('ue\.commandline'\) \?\? '';/g, "const commandLine: string = '';"));
const rules = path.join(project, 'entry/obfuscation-rules.txt');
if (!fs.existsSync(rules)) fs.writeFileSync(rules, '');
const notices = fs.readFileSync(path.join(__dirname, '../unreal/NOTICE.txt'), 'utf8');
const raw = path.join(project,'entry/src/main/resources/rawfile');
fs.mkdirSync(raw,{recursive:true});
fs.writeFileSync(path.join(raw, 'NOTICE.txt'), notices);
fs.copyFileSync(path.join(__dirname, '../LICENSES/MIT.txt'),path.join(raw,'MIT.txt'));
console.log('Unsigned export configured', app.app.bundleName, app.app.versionName);

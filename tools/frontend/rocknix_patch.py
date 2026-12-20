"""Runtime-selected ROCKNIX paths; leaves ordinary Knulli paths unchanged."""
def menu(source, pending, original, change):
    path='es-app/src/guis/GuiMenu.cpp'
    text=pending.get(path,original(source,path))
    text=change(text,'#include "guis/GuiMenu.h"','''#include "guis/GuiMenu.h"
#include <cstdlib>
#include <cstring>
namespace {
bool slotRocknixMenu(){const char*p=std::getenv("SLOT_PLATFORM");return p&&std::strcmp(p,"rocknix")==0;}
}''')
    text=change(text,'''void GuiMenu::addEntry(const std::string& name, bool add_arrow, const std::function<void()>& func, const std::string iconName)
{''','''void GuiMenu::addEntry(const std::string& name, bool add_arrow, const std::function<void()>& func, const std::string iconName)
{
    // These tools manage Knulli firmware, not the host ROCKNIX installation.
    if(slotRocknixMenu()&&(name==_("UPDATES & DOWNLOADS")||name==_("DEVICE SETTINGS")
        ||name==_("SYSTEM SETTINGS")||name==_("NETWORK SETTINGS")))return;''')
    text=change(text,'''if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::GAMESETTINGS))
\t\t\taddEntry(GuiControllersSettings::getControllersSettingsLabel()''','''if (!slotRocknixMenu() && ApiSystem::getInstance()->isScriptingSupported(ApiSystem::GAMESETTINGS))
\t\t\taddEntry(GuiControllersSettings::getControllersSettingsLabel()''')
    text=change(text,'\n\t\taddEntry(GuiControllersSettings::getControllersSettingsLabel(), true, [window] { GuiControllersSettings::openControllersSettings(window); }, "iconControllers");\n',
        '\n\t\tif(slotRocknixMenu())addEntry(_("CONFIGURE INPUT"),true,[this]{openConfigInput();},"iconControllers");\n'
        '\t\telse addEntry(GuiControllersSettings::getControllersSettingsLabel(), true, [window] { GuiControllersSettings::openControllersSettings(window); }, "iconControllers");\n')
    return text


def paths(source, original, change):
    text = original(source, 'es-core/src/Paths.cpp')
    text = change(text, '#include <map>', '#include <map>\n#include <cstdlib>\n#include <cstring>')
    return change(text, '\tloadCustomConfiguration(true); // Load paths overrides from emulationstation.ini file', '''
    const char* slotPlatform = std::getenv("SLOT_PLATFORM");
    if (slotPlatform && std::strcmp(slotPlatform, "rocknix") == 0) {
        // Slotted's settings stay private; the firmware continues to own games,
        // emulator configuration and the stock frontend installation.
        mRootPath = "/storage";
        mEmulationStationPath = getExePath();
        mUserEmulationStationPath = "/storage/.config/slotted/frontend";
        mLogPath = "/tmp/slotted";
        mScreenShotsPath = "/storage/screenshots";
        mSaveStatesPath = "/storage/roms/savestates";
        mThemesPath = "/usr/share/themes";
        mUserThemesPath = "/storage/.config/emulationstation/themes";
        mSystemConfFilePath = mUserEmulationStationPath + "/system.cfg";
        mVersionInfoPath = "/etc/os-release";
        mUserMusicPath = "/storage/roms/music";
        mTimeZonesPath = "/usr/share/zoneinfo/";
    }
\tloadCustomConfiguration(true); // Load paths overrides from emulationstation.ini file''')

import unittest
from tools.platforms.rocknix.display import config_text, INCLUDE

BASE='''output DSI-2 pos 0 0
for_window [app_id="emulationstation"] reload
exec_always swaymsg '[app_id="emulationstation"]' focus output DSI-2, output DSI-1 power off
exec_always swaymsg '[app_id="emulationstation"]' seat seat1 fallback yes
for_window [app_id="drastic"] output DSI-1 power on
'''


class RocknixDisplay(unittest.TestCase):
    def test_idempotent_and_reversible(self):
        active=config_text(BASE,True)
        self.assertEqual(config_text(active,True),active)
        self.assertEqual(config_text(active,False),BASE)
        self.assertEqual(active.count(INCLUDE),1)

    def test_other_rules_and_later_edits_survive(self):
        active=config_text(BASE,True)
        self.assertIn('\nfor_window [app_id="drastic"] output DSI-1 power on\n',active)
        self.assertIn('\nexec_always swaymsg \'[app_id="emulationstation"]\' seat seat1 fallback yes\n',active)
        extra='bindsym F10 exec my-tool\n'
        self.assertEqual(config_text(active+extra,False),BASE+extra)


if __name__=='__main__':unittest.main()

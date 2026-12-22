"""Exercise the RPG through its public console and save-file interfaces."""

import errno
import os
from pathlib import Path
import pty
import re
import select
import subprocess
import sys
import tempfile
import time
import unittest


GAME = Path(sys.argv.pop(1)).resolve()
UNITS = Path(sys.argv.pop(1)).resolve()
SCENE_ART = Path(__file__).resolve().parents[1] / "Game" / "SceneArt.hpp"
ILLUSTRATIONS = dict(re.findall(r'(\w+) = R"art\((.*?)\)art";',
                                SCENE_ART.read_text(encoding="utf-8"), re.S))


def save_text(stage, *, hero=0, hp=10, equipped=0, curse=0, searched=0,
              progress=(0, 0, 0, 0, 0, 0), items=()):
    return (
        f"VERMIS_SAVE 3\n{stage} {hero} {hp} {equipped} {curse} 0\n{searched}\n"
        + " ".join(map(str, progress))
        + "\n" + " ".join(map(str, (len(items), *items))) + "\n"
    )


def play(keys, fixture=None, *, block_save=False):
    with tempfile.TemporaryDirectory() as directory:
        saved = Path(directory) / "vermis.sav"
        if fixture is not None:
            saved.write_text(fixture, encoding="utf-8")
        if block_save:
            (Path(directory) / "vermis.sav.tmp").mkdir()
        completed = subprocess.run(
            [GAME], cwd=directory, input="\n".join(map(str, keys)) + "\n",
            capture_output=True, text=True, encoding="utf-8", check=True, timeout=10,
        )
        final = saved.read_text(encoding="utf-8") if saved.is_file() else None
        return completed.stdout, final


class GameCli(unittest.TestCase):
    def assert_in_order(self, output, *pieces):
        position = 0
        for piece in pieces:
            found = output.find(piece, position)
            self.assertNotEqual(found, -1, f"Expected after offset {position}: {piece[:160]!r}")
            position = found + len(piece)

    def test_new_game_inventory_save_and_load(self):
        keys = ["bad", 2, 1, 2, 2, 1, 1, 2, 3, 1, 1, 3, 4, 5, 2, 5, 3]
        out, saved = play(keys)
        self.assert_in_order(out, "Введите номер", "Сохранение отсутствует", "Предыстория:",
                             "Окрестности", "Оружие: Змеиный клык", "Инвентарь пуст.",
                             "Игра сохранена.", "Сохранение загружено.")
        self.assertEqual(saved, save_text(0, hp=13))

    def test_back_from_hero_selection_and_failed_save(self):
        out, saved = play([1, 6, 1, 2, 1, 4, 5, 3], block_save=True)
        self.assert_in_order(out, "Назад", "Провидец", "Ошибка записи сохранения.")
        self.assertIsNone(saved)

    def test_leave_sword_search_knight_and_check_summary(self):
        keys = [1, 1, 1, 1, 1, 2, 1, 6, 1, 1, 1, 2, 6, 1, 1, 1, 1, 1, 1, 5, 3]
        out, _ = play(keys)
        self.assert_in_order(out, "== Кладбище ==", ILLUSTRATIONS["Cemetery"],
                             ILLUSTRATIONS["Skeleton"], ILLUSTRATIONS["WhistlingDeath"],
                             "Взять Свистящую смерть?", "Свистящая смерть осталась в гробу.",
                             "== Одинокий Рыцарь ==", ILLUSTRATIONS["LonelyKnight"],
                             "В инвентарь добавлен предмет.", "Ты уже обыскал рыцаря.",
                             ILLUSTRATIONS["CryptEntrance"], "Итог первой главы",
                             "Отрубленный палец рыцаря в инвентаре.")

    def test_cursed_summary_and_discarded_knight_item(self):
        fixture = save_text(5, curse=1, equipped=3, searched=1, items=(3,))
        out, _ = play([2, 2, 1, 3, 2, 5, 3], fixture)
        self.assert_in_order(out, "Оружие: Свистящая смерть", "Бонус к атаке +2",
                             "Состояния: Проклятие.", "Свистящая смерть была взята.",
                             "Герой выбросил отрубленный палец.")

    def test_cemetery_defeat_and_interruption(self):
        fixture = save_text(1, hero=1, items=(2,))
        out, _ = play([2, 1, 1] + [2] * 10 + [3], fixture)
        self.assert_in_order(out, "Проклятие", "Мёртвый воин открыл глаза.",
                             "Бой с Мёртвым воином", "Ты блокируешь удар.", "ПОРАЖЕНИЕ")
        out, _ = play([2, 1, 1], fixture)
        self.assertIn("Бой с Мёртвым воином", out)
        self.assertNotIn("ПОРАЖЕНИЕ", out)

    def test_skull_blessing_hidden_passage_and_all_catacomb_art(self):
        fixture = save_text(5, hero=1, hp=5, searched=1, items=(2, 7))
        keys = [2, 6, 7, 7, 1, 6, 6, 8, 7, 7, 7, 2, 6, 6, 8, 7, 2, 6, 4, 5, 3]
        out, saved = play(keys, fixture)
        self.assert_in_order(out, "== Вход, ведущий в усыпальницу ==", ILLUSTRATIONS["CryptEntrance"],
                             "== Катакомбы бедняков ==", ILLUSTRATIONS["PaupersCatacombs"],
                             "== Восьмиугольный оссуарий ==", "не потревожив стража",
                             "Ты забираешь каменную половину черепа", "== Памятник", ILLUSTRATIONS["MotherMonument"],
                             "Здоровье восстановлено", "Открывается потайной ход",
                             "== Согнутый клинок", ILLUSTRATIONS["Bonebreaker"],
                             "== Каменные охотники", ILLUSTRATIONS["StoneHunters"],
                             "== Конец пути ==", ILLUSTRATIONS["EndOfThePath"],
                             "== Воплощение разложения ==", ILLUSTRATIONS["DecayIncarnate"],
                             "Игра сохранена.")
        self.assertEqual(saved, save_text(6, hero=1, hp=10, searched=1,
                                         progress=(1, 1, 1, 0, 0, 0), items=(2, 7)))

    def test_stealth_failure_triggers_guard(self):
        out, _ = play([2, 7, 1], save_text(8, hero=1))
        self.assert_in_order(out, "Под ногой хрустит кость.", "=== Страж оссуария ===")

    def test_bonebreaker_can_be_equipped_and_discarded(self):
        fixture = save_text(9, progress=(1, 1, 0, 1, 0, 0))
        out, _ = play([2, 7, 3, 1, 1, 2, 3, 1, 1, 3, 5, 3], fixture)
        self.assert_in_order(out, "Ты забираешь Костелом.", "Взять в руки", "Оружие: Костелом",
                             "Бонус к атаке +1", "Костелом (в руках)", "Инвентарь пуст.")

    def test_boss_defeat_and_unlocked_exit(self):
        out, _ = play([2, 7, 1, 2, 3], save_text(10, hp=1))
        self.assert_in_order(out, "Воплощение разложения", "Вступить в бой",
                             "Получено урона: 1.", "ПОРАЖЕНИЕ", "Катакомбы не отпустили")
        out, _ = play([2, 7, 5, 3], save_text(10, progress=(0, 0, 0, 0, 0, 1)))
        self.assert_in_order(out, "Выйти к свету", "== Выход к свету ==", "Ты выходишь из катакомб")

    def test_unit_rules_and_save_format(self):
        with tempfile.TemporaryDirectory() as directory:
            subprocess.run([UNITS], cwd=directory, check=True, timeout=10, stdout=subprocess.PIPE)

    def test_terminal_effects(self):
        master, slave = pty.openpty()
        env = {key: value for key, value in os.environ.items() if key not in {"NO_COLOR", "NO_ANIMATION"}}
        env["TERM"] = "xterm"
        with subprocess.Popen([UNITS, "--terminal"], stdout=slave, stderr=slave, env=env) as process:
            os.close(slave)
            try:
                output = bytearray()
                deadline = time.monotonic() + 12
                while time.monotonic() < deadline:
                    if not select.select([master], [], [], 0.2)[0]:
                        continue
                    try:
                        chunk = os.read(master, 4096)
                    except OSError as error:
                        if error.errno == errno.EIO:
                            break
                        raise
                    if not chunk:
                        break
                    output.extend(chunk)
                self.assertEqual(process.wait(timeout=2), 0)
            finally:
                if process.poll() is None:
                    process.kill()
                os.close(master)
        text = output.decode("utf-8").replace("\r\n", "\n")
        self.assert_in_order(text, "\x1b[33mЗаголовок", "\x1b[96mЁж", "Plain", "Blink", "Shake", "Full", "Low", "Top\nBottom")
        self.assertGreater(text.count("\x1b[2K"), 10, "terminal effects actually redraw the line")


if __name__ == "__main__":
    unittest.main(verbosity=2)

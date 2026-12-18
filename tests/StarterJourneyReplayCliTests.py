#!/usr/bin/env python3
"""Production CLI replay checks; never edits gameplay state to arrange outcomes."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

PARSER = argparse.ArgumentParser()
PARSER.add_argument("--tool", type=Path, required=True)
PARSER.add_argument("--world", type=Path, required=True)
ARGS = PARSER.parse_args()
TOOL = ARGS.tool.resolve()
WORLD = ARGS.world.resolve()

class StarterJourneyReplayCliTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="embervale journey ")
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.scratch = self.root / "private saves"
        self.scratch.mkdir()
        (self.root / "saves").mkdir()
        self.sentinel = self.root / "saves/development-player.save"
        self.sentinel.write_bytes(b"existing player profile must stay untouched\n")
        self.world = self.root / "world with spaces.json"
        self.world.write_bytes(WORLD.read_bytes())
        self.environment = os.environ.copy()
        for key in ("TMPDIR", "TEMP", "TMP"):
            self.environment[key] = str(self.scratch)

    def run_tool(self, *arguments):
        return subprocess.run([str(TOOL), *map(str, arguments)], cwd=self.root,
            env=self.environment, capture_output=True, text=True, timeout=60)

    def assert_isolated(self):
        self.assertEqual(self.sentinel.read_bytes(), b"existing player profile must stay untouched\n")
        self.assertEqual(sorted(p.relative_to(self.root).as_posix() for p in self.root.rglob("*") if p.is_file()),
            ["saves/development-player.save", "world with spaces.json"])
        self.assertEqual(list(self.scratch.iterdir()), [])

    def assert_comparable_first_fight(self, preparation, journey):
        self.assertGreaterEqual(journey["first_attack_command_start_tick"], preparation["simulation_ticks"])
        self.assertGreater(journey["first_combat_ticks"], 0)
        self.assertEqual(journey["first_combat_ticks"],
                         journey["first_kill_tick"] - journey["first_attack_command_start_tick"])
        self.assertGreater(journey["tutorial_return_tick"], journey["first_kill_tick"])
        self.assertLessEqual(journey["tutorial_return_tick"], journey["total_simulation_ticks"])
        for key in ("first_combat_attack_xp", "first_combat_defence_xp", "first_combat_food_consumed"):
            self.assertGreaterEqual(journey[key], 0, key)
        self.assertLessEqual(journey["first_combat_food_consumed"], journey["food_consumed"])
        self.assertLessEqual(journey["first_combat_food_consumed"], preparation["cooked_meat_carried"])

    def test_full_journey_repeatable_and_isolated(self):
        first = self.run_tool("--replay-starter-journey", "--world", self.world)
        second = self.run_tool("--replay-starter-journey", "--world", self.world)
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertEqual(first.stdout, second.stdout, "Fresh process replay must be reproducible")
        result = json.loads(first.stdout)
        self.assertEqual(result["kind"], "authoritative-starter-journey-replay")
        preparation, journey = result["preparation"], result["journey"]
        self.assert_comparable_first_fight(preparation, journey)
        self.assertEqual(preparation["profile"], "fresh")
        self.assertEqual(preparation["starting_coins"], 0)
        self.assertFalse(preparation["injected_materials_or_xp"])
        self.assertLess(preparation["first_shield_equipped_tick"], preparation["first_sword_equipped_tick"])
        self.assertLess(preparation["first_sword_equipped_tick"], preparation["simulation_ticks"])
        self.assertTrue(journey["all_checks_passed"])
        self.assertTrue(journey["authoritative_commands_only"])
        self.assertFalse(journey["injected_damage_stats_items_or_xp"])
        self.assertFalse(journey["human_pacing_measured"])
        self.assertFalse(journey["visible_playthrough_performed"])
        self.assertEqual(journey["first_combat_target"], "owner_scoped_practice_mossling")
        self.assertEqual(journey["first_combat_damage_dealt"], 10)
        # A quicker practice kill can legitimately finish before retaliation.
        self.assertGreaterEqual(journey["first_combat_damage_taken"], 0)
        self.assertGreater(journey["first_combat_minimum_health"], 0)
        self.assertGreater(journey["food_consumed"], 0)
        self.assertGreater(journey["actual_health_restored"], 0)
        for key in ("full_health_food_rejected_without_consumption", "waited_for_post_combat_bank",
                    "waited_for_return_to_mara", "dead_save_rejected_preserving_checkpoint",
                    "protected_items_conserved", "recovery_reclaimed_exactly_once",
                    "ground_pickup_exercised_with_owned_loot_type"):
            self.assertTrue(journey[key], key)
        self.assertEqual(journey["monster_loot_delivery"], "direct_to_inventory")
        self.assertGreaterEqual(journey["loot_items_received_and_banked"], 1)
        self.assertGreater(journey["respawn_delay_ticks"], 0)
        self.assertLess(journey["total_simulation_ticks"], 20000)
        self.assertEqual(journey["primary_play_sessions"], 2)
        self.assertTrue(journey["world_and_rng_restart_on_reload"])
        checks = {c["stage"]: c for c in journey["save_round_trips"]}
        self.assertEqual(set(checks), {"prepared", "awaiting-bank", "awaiting-mara",
                                     "post-combat", "pending-recovery", "recovered"})
        for check in checks.values():
            self.assertTrue(check["canonical_bytes_equal"])
            self.assertTrue(check["live_state_unchanged"])
            self.assertTrue(check["items_equal"])
        self.assertTrue(checks["awaiting-bank"]["reload_idle_tick_checked"])
        self.assertTrue(checks["awaiting-mara"]["reload_idle_tick_checked"])
        self.assertTrue(checks["pending-recovery"]["pending_recovery_pile"])
        self.assertGreater(checks["pending-recovery"]["pile_remaining_ticks"], 0)
        self.assertFalse(checks["recovered"]["pending_recovery_pile"])
        stages = journey["stages"]
        self.assertEqual(journey["tutorial_return_tick"],
                         next(s["cumulative_ticks"] for s in stages if s["name"] == "return_to_mara"))
        self.assertLess(journey["tutorial_return_tick"], journey["total_simulation_ticks"])
        self.assertEqual(journey["first_combat_food_consumed"],
                         sum(e["stage"] == "first_combat" for e in journey["food_events"]))
        ticks = [s["cumulative_ticks"] for s in stages]
        self.assertEqual(ticks, sorted(ticks))
        self.assertGreater(journey["total_simulation_ticks"], journey["first_kill_tick"])
        self.assert_isolated()

    def test_short_journey_repeatable_and_isolated(self):
        first = self.run_tool("--replay-starter-short-journey", "--world", self.world)
        second = self.run_tool("--replay-starter-short-journey", "--world", self.world)
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertEqual(first.stdout, second.stdout)
        result = json.loads(first.stdout)
        self.assertEqual(result["kind"], "authoritative-starter-short-journey-replay")
        preparation, journey = result["preparation"], result["journey"]
        self.assert_comparable_first_fight(preparation, journey)
        self.assertEqual(journey["first_combat_food_consumed"], 0)
        self.assertEqual(journey["tutorial_return_tick"], journey["total_simulation_ticks"])
        self.assertEqual(preparation["gathered"], {"normal_logs": 1, "copper_ore": 3, "tin_ore": 3})
        self.assertEqual(preparation["first_shield_equipped_tick"], 0)
        self.assertEqual(preparation["quest_coins_earned"], 0)
        self.assertEqual(preparation["cooked_meat_carried"], 0)
        self.assertEqual(journey["gathering_progress_before_combat"], 1)
        self.assertEqual(journey["mining_progress_before_combat"], 3)
        self.assertEqual(journey["first_combat_target"], "owner_scoped_practice_mossling")
        self.assertEqual(journey["first_combat_damage_dealt"], 10)
        self.assertGreater(journey["first_combat_minimum_health"], 0)
        self.assertGreaterEqual(journey["first_combat_attack_xp"], 0)
        self.assertGreaterEqual(journey["first_combat_defence_xp"], 0)
        self.assertEqual(journey["food_consumed"], 0)
        self.assertGreater(journey["loot_quantity_banked"], 0)
        self.assertEqual(journey["quest_coins_earned_after_combat"], 20)
        self.assertEqual(journey["save_round_trip_count"], 4)
        for key in ("resumed_after_bank", "resumed_world_and_rng_restart", "resumed_owned_items_equal"):
            self.assertTrue(journey[key], key)
        self.assertEqual(journey["resumed_save_round_trip_count"], 1)
        self.assertEqual(journey["resumed_quest_coins_earned_after_combat"],
                         journey["quest_coins_earned_after_combat"])
        self.assertGreater(journey["resumed_start_tick"], journey["first_kill_tick"])
        self.assertLess(journey["resumed_start_tick"], journey["tutorial_return_tick"])
        self.assertGreater(journey["resumed_tutorial_return_tick"], journey["resumed_start_tick"])
        self.assertLess(journey["resumed_tutorial_return_tick"], 20000)
        for key in ("all_checks_passed", "authoritative_commands_only", "both_basic_quests_completed",
                    "waited_for_post_combat_bank", "waited_for_return_to_mara"):
            self.assertTrue(journey[key], key)
        for key in ("injected_damage_stats_items_or_xp", "human_pacing_measured",
                    "visible_playthrough_performed", "death_recovery_exercised"):
            self.assertFalse(journey[key], key)
        self.assertGreater(journey["total_simulation_ticks"], journey["first_kill_tick"])
        self.assertLess(journey["total_simulation_ticks"], 20000)
        self.assert_isolated()

    def test_short_journey_requires_world_and_rejects_save_argument(self):
        for arguments in (("--replay-starter-short-journey",),
                          ("--replay-starter-short-journey", "--save", self.sentinel)):
            run = self.run_tool(*arguments)
            self.assertEqual(run.returncode, 2, run.stderr)
            self.assertEqual(run.stdout, "")
        self.assert_isolated()

    def test_upgrade_mode_keeps_existing_scope_and_creates_no_saves(self):
        run = self.run_tool("--replay-starter-upgrade", "--world", self.world)
        self.assertEqual(run.returncode, 0, run.stderr)
        report = json.loads(run.stdout)
        self.assertEqual(report["kind"], "authoritative-starter-upgrade-replay")
        self.assertEqual(report["tutorial_step"], "SAFE_COMBAT")
        self.assertNotIn("journey", report)
        self.assert_isolated()

    def test_rejects_attempt_to_select_an_existing_player_save(self):
        run = self.run_tool("--replay-starter-journey", "--save", self.sentinel)
        self.assertEqual(run.returncode, 2, run.stderr)
        self.assertEqual(run.stdout, "")
        self.assert_isolated()

    def test_requires_a_selected_world_for_the_full_journey(self):
        run = self.run_tool("--replay-starter-journey")
        self.assertEqual(run.returncode, 2, run.stderr)
        self.assertEqual(run.stdout, "")
        self.assert_isolated()

    def test_missing_world_fails_without_touching_profiles(self):
        run = self.run_tool("--replay-starter-journey", "--world", self.root / "missing.json")
        self.assertEqual(run.returncode, 1, run.stderr)
        self.assertEqual(run.stdout, "")
        self.assert_isolated()

if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]])

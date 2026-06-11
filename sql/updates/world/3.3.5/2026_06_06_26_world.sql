-- Private Server X Season 1 RFC: Bazzalan custom assassin encounter text.

DELETE FROM `creature_text` WHERE `CreatureID` = 11519;
INSERT INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
(11519, 0, 0, 'Breathe deep. The poison works faster that way.', 14, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan aggro'),
(11519, 1, 0, 'Venom will choose for me.', 14, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan 70'),
(11519, 2, 0, 'Smoke hides the blade.', 14, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan 40'),
(11519, 3, 0, 'Every shadow has my knife.', 14, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan 20'),
(11519, 4, 0, 'Venom mark blooms. Spread out!', 41, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan venom mark'),
(11519, 5, 0, 'Smoke hides the ambush. Keep moving!', 41, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan smoke ambush'),
(11519, 6, 0, 'False blades rush from the dark. Kill the decoys!', 41, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan false blades');

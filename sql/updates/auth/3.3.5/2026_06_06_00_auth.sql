-- Re-enable Wrath account access so Death Knights can be created.

UPDATE `account` SET `expansion` = 2 WHERE `expansion` < 2;

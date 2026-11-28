-- Dados iniciais para testar localmente. Roda só na primeira vez que o banco é criado.
-- Conta: admin / admin (senha em SHA1, padrão do TFS 1.4.2)

INSERT INTO `accounts` (`id`, `name`, `password`, `type`, `premium_ends_at`, `email`, `creation`)
VALUES (1, 'admin', SHA1('admin'), 6, 0, '', UNIX_TIMESTAMP()); -- 6 = ACCOUNT_TYPE_GOD (5 e community manager)

-- posição 0,0,0 = nasce no templo da cidade (town_id 1 = Trekolt, no mapa forgotten)
INSERT INTO `players` (`name`, `group_id`, `account_id`, `level`, `vocation`, `health`, `healthmax`, `experience`,
                       `looktype`, `lookhead`, `lookbody`, `looklegs`, `lookfeet`, `mana`, `manamax`, `cap`, `sex`, `town_id`)
VALUES
  ('Admin', 6, 1, 100, 0, 1000, 1000, 15694800, 75, 0, 0, 0, 0, 1000, 1000, 10000, 1, 1),
  ('Knight Teste', 1, 1, 8, 4, 185, 185, 4200, 131, 78, 69, 58, 76, 35, 35, 470, 1, 1);

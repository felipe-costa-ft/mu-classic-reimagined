# MU Online Classic Reimagined

- Prioridade atual — [Fase 0 do cliente](docs/CLIENT_PHASE_0.md). Preserve arte e cadência. Valide cada mudança dentro do jogo antes de avançar. Adie novos sistemas de gameplay até a aprovação da fase, salvo justificativa técnica documentada.

- Leia [visão](docs/PROJECT_VISION.md), [arquitetura](docs/CURRENT_ARCHITECTURE.md) e [lacunas](docs/TECHNICAL_GAP_ANALYSIS.md) antes de alterar código. Para conteúdo, consulte [design](docs/GAME_DESIGN.md), [Lorencia](docs/VERTICAL_SLICE.md) e [plano](docs/DEVELOPMENT_ROADMAP.md). Propostas dependem de validação.
- Preserve identidade 0.99B, liberdade de comércio e farm, PvE solo e PvP opcional. Sem pay-to-win. Verifique o fluxo no código antes de assumir suporte.
- Prefira pequenas mudanças no servidor, conteúdo autoral declarativo versionado e regras testáveis. O servidor valida objetivos e recompensas. Proteja as quests clássicas e a compatibilidade do protocolo.
- Consulte [setup](docs/SETUP.md). Não reinicie o ambiente ativo nem rode deploy sobre configurações locais para testar regras. Use banco isolado para integração. Informe testes executados, limitações e mudanças de comportamento. Atualize as referências pertinentes.
- Respeite [NOTICE](NOTICE.md). Não versionar pacotes, dados proprietários, binários externos, credenciais, dumps ou logs locais. Revise o diff e preserve mudanças do usuário.
- Em MuMain-099B siga também as [instruções locais](MuMain-099B/AGENTS.md). Distinga o fork do cliente clássico.

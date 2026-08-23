# Stage 8 human-judgment contract v0.1

The owner judges only whether NEXA represented what the owner is trying to make true.
The judgment does not validate reality, feasibility, evidence, safety, authority or a
solution.

## Verdicts

- `ACCEPT` — the offered interpretation adequately represents the intended purpose.
- `CORRECT <correction>` — the interpretation materially misses or overstates the
  purpose; the supplied correction becomes a preserved refinement event.
- `UNRESOLVED <reason>` — the purpose cannot yet be represented adequately from the
  interaction.

`ACCEPT` requires no refinement. The system must not request one merely to make the
session look interactive.

The owner may stop the session. A stopped session is recorded as incomplete and is not
silently converted into any verdict.


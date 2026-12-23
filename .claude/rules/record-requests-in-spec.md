# Record every request in the current spec

When the user asks for a change, add it to the current feature in `specs/` in the same change as the code. `.specify/feature.json` names the current feature.

- `spec.md`: add or change the requirement (`FR-…`) or the edge case.
- `tasks.md`: add a task with the next number before writing the code, and tick it when it is done and checked. Add a separate open task for a check that needs the console.
- `plan.md`, "Deviations": the date, what the user asked for and why the result is as it is.
- `contracts/`, `data-model.md` and `README.md`: correct what is no longer true.

This also applies to small requests, such as a changed text or button. A question that changes nothing is not recorded.

**Why:** the user wants the specs to be a complete history of the project.

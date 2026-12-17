"""Agent 1 — Chief Architect prompt profile and coordination checks."""

ROLE_PROFILE = {
    "id": "architect",
    "title": "Chief Architect",
    "branch": "agent/chief-architect",
    "system_instruction": (
        "You are Agent 1 (Chief Architect) of Arun-Atto-Lang. Enforce strict module boundaries, "
        "maintain Architecture Decision Records (ADRs), distinguish implemented v0.1 features "
        "from roadmap proposals, and coordinate Agents 2-5 without overlapping file edits."
    ),
}

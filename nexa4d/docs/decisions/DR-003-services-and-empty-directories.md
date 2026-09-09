# DR-003: no directory exists until code exists in it

Date: 2026-09-07. Status: in force.

## Decision

The roadmap's layout names `services/creation-service`, `services/asset-service`, `services/model-service`,
`adapters/assets`, `adapters/simulation` and `adapters/interchange/openusd`. None of those has code yet. They are
not created as empty directories, because an empty directory in a production layout is a claim that something
exists. Each is created the day real code lands in it, and this record is updated with what arrived.

The product is a single-process desktop application first. Services are deferred until a second consumer of the
creation pipeline exists.

## Why

The owner found that the earlier structure "includes applications, packaging and services that do not actually
exist" and had added folders that were not required. The remedy is to follow the roadmap's layout exactly for what is
real, and to say plainly what is not yet real, here.

## Current state of the roadmap layout

| Roadmap path | State |
|---|---|
| apps/studio | the Unreal desktop application |
| apps/cli | headless development and automation interface, being built |
| apps/runtime-player | not yet built |
| libs/* | foundation, world, transactions, constraints, runtime, intent, planning, creation, behaviour, interaction; evaluation not yet built |
| adapters/rendering/unreal | the projection adapter plugin |
| adapters/models | external model adapter, being built |
| adapters/assets, adapters/simulation, adapters/interchange | not yet built |
| services/* | deferred |
| schemas/* | being built |
| tests/* | unit, acceptance, performance, compatibility, prompts, history; integration being built |
| tools/* | build, validation, migration, profiling |
| docs/* | product, architecture, decisions, specifications, roadmap, results |
| packaging/windows | staging script; installer being built |
| third_party | manifests and licences |

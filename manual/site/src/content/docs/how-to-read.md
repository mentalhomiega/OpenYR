---
title: How to read the manual
description: The kinds of page in the manual and how to read them.
---

The manual documents the OpenYR engine, the files it reads, and the source that implements it.

## Kinds of page

- **Reference entries** describe one INI key, enum, trigger record, or command. Each has a short specification followed by notes on behavior.
- **Reference tables** list every setting accepted by a file, section, or object type, and link to the entry for each one. [`Rules`](/reference/rules/) is the table for `rules.ini`.
- **Feature pages** describe one runtime behavior in the order the engine decides it, and link to the settings that control it.
- **Guides** state the steps of one task and the conditions under which it fails.
- **Using OpenYR pages** cover setup, configuration, compatibility, migration, and troubleshooting for the current OpenYR version.
- **Format pages** describe a file's role, how the engine loads it, and the layout of its records.
- **Engine internals** describe the implementation behind a subsystem and the ownership boundaries it keeps. They assume repository familiarity.
- **Change records** state one deliberate engine change and, when it is breaking, the migration it requires.
- **[Glossary](/glossary/) entries** define a word that recurs across the manual without a shorter synonym, and link to the page that explains it in full.

## Finding a page

The sidebar first lists the manual's parts, and selecting one lists that part's pages. Parts group pages by subject, so one kind of page can appear in several parts. The current page is marked. When the part's list does not name an entry, the page that contains it is marked instead.

Search covers every page. Two filters narrow the results: **Part of the manual** and **Topic**.

## Reading a reference entry

[`Power`](/keys/power/) is an example of a reference entry. It has a separate specification for each scope it is read in.

### Specifications

An INI key specification lists the exact spelling, file, section selector, applicable object types, and value type accepted by the current engine.

Section selectors are shown in INI syntax:

- `[General]` is a literal section name.
- `[<ObjectType ID>]` uses the ID of the object type being defined.
- `[<Image ID>]` uses the value of [`Image=`](/keys/image/). When `Image=` is omitted, the read uses the object type ID, or no section at all where the engine defines no fallback.

Some keys are read from more than one file or section. Their specifications list the read order and precedence rule.

Scripting specifications list the numeric ID, stable engine ID, editor metadata, parameters, and serialized INI record.

### Behavior notes

The text below a specification gives behavior, limits, examples and failure cases. It does not repeat the specification fields.

### When omitted

Omission behavior can be a literal value, computed, inherited, unchanged, or context-dependent. A literal value is displayed as code, and a literal empty string as `(empty)`.

**Not documented** means this page does not yet state the omission behavior. It does not mean that the engine has no default. **Partially documented** means that only some meanings of a multi-scope key have an omission record.

**Varies by type** means a multi-scope key has an omission record for every one of its meanings, and they differ.

### Scopes

A scope is one engine reading of a key spelling: one kind of INI section, in one file, read for one purpose. Most keys have a single scope, but some spellings are read in several unrelated places: `Power` is a BuildingType's power figure in one scope and a Tiberium type's damage figure in another. Such a key's page carries one specification per scope.

Each scope has its own heading on the key page, titled by what that reading means, with a stable anchor other pages link to directly: [`Power`](/keys/power/#scope-tiberium) is the Tiberium reading. The specification fields (file, section, applicable types, value type) and the omission behavior belong to each scope separately, because the same spelling can default differently for each of its readers.

The summary at the top of a multi-scope page covers every scope in one sentence, and is what reference tables display; the differences live in the scope sections below it.

Spellings that differ only by uppercase or lowercase letters are distinct keys, not scopes of one key.

## Releases and history

Everything the engine accepted before versioning began is the vanilla baseline, so baseline entities have no **Added in** label. An entity that OpenTS or OpenYR has added or changed carries an **Added in** or **Changed in** label, and the full timeline behind it sits at the foot of the page. Removed entities remain available at their established routes for exact searches and compatibility work.

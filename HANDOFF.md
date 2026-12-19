Step 04 complete by director decision at 00:53. Earlier status below is historical.

# Europa: Entrenched · Current handoff

P02 Step 04 · [Raised pickup swipe and Fable integration notes](P02/HANDOFF.md#gather-pickup) · [Motion study](http://127.0.0.1:49204/Reports/Step-04/index.html#gather).

**P02 · [Step 04 in progress](P02/HANDOFF.md#step-04-expedition)** · Director started both leads at 19:06. [Register](P02/STATUS.md) supersedes earlier step status below. [GPT R8 approved · Fable resume notes](P02/HANDOFF.md#step-04-creative-review-08).

**18 December 2026 · P02 Step 03 [R5 creative delivery](P02/HANDOFF.md#step-03--revision-5) approved by the director. Step 02 approved. [Step 03 packaged at 15:08](P02/Verification/Step-03/Equipment-report.md) with 304 scripted checks passed. Manual review, open issues and final approval pending.** The director approved [The First Hour](P02/PROTOTYPE_02.md) and the trial ending at shutdown. Read the [current assignment](P02/HANDOFF.md). Both leads resumed Step 03 at 15:54.

**Step 03 · Fable follow-up.** The director added [holstering through the belt wheel](P02/HANDOFF.md#step-03--radial-belt-holstering) after the 15:08 package. Fable reported the wheel change coded at 15:57. Package verification and integration of the free arm clips and parked lamp remain to confirm.

[Private project desk](ReviewDesk/README.md) · [Step 02 report](P02/Reports/Step-02/index.html) · [Step 03 interactive study](P02/Reports/Step-03/index.html). Check both team and feature inboxes on each work cycle.

**18 December · [Review rule for new steps](README.md#step-reports).** GPT opens a full webpage showing only its creative work, including every new or revised art asset and visual. The director reviews Fable’s work in the playable build. Creative approval and step approval remain separate.

**18 December · Step authorization.** The director can now confirm Start step in the [prototype plan](http://127.0.0.1:48732/#Plan) to launch both leads for that step. Keep the [register](P02/STATUS.md) current. Installing the desk update authorized no prototype work.

Keep each prototype independent. [P01 is closed](P01/HANDOFF.md#prototype-01-closeout) at the approved 10:22 Windows build. Leave it unchanged. [Responsibilities](EUROPA_ENTRENCHED.md#project-responsibilities) · [Project layout](README.md#prototype-layout).

**Desk permissions · Director requirement.** Let the director grant selected permissions until explicitly revoked, including across worker turns and Desk restarts. Preserve prior one-time decisions. Verify persistence, agent separation and revocation with simulated requests before deploying. Keep active work and pending approvals intact during the update.

**Implemented by GPT under the director's project management authorization.** The [Permissions page](http://127.0.0.1:48732/#Permissions) supports persistent tool switches, exact commands from live requests, history or manual entry, and optional build monitoring. All 23 tests passed. Desktop and mobile browser checks used simulated agents. Live deployment is queued until the current Desk is idle.

**Always allow by tool** provides independent Fable PowerShell, Fable Bash and GPT shell switches. Codex exposes a generic command approval category. Each switch starts off and requires director confirmation. No grant was made by requesting this feature.

Once enabled, approve every matching native command request from that project's Desk worker regardless of command text, arguments, working directory, foreground or background execution. Persist until explicitly disabled. Leave separate file, network, elevated access and policy requests independent. Preserve native restrictions. Show which rule allowed each request, make broad grants visible when managing narrower rules and explain that disabling a switch leaves independent grants in force. Never replay past requests. Test with simulated events across restarts, including distinct commands, cross-agent and cross-tool isolation, revocation, and preservation of prior rules. Deploy only when active work and pending approvals have cleared.

**18 December · Desk permission additions by Fable, at the director's direct request while GPT was busy.** One-off deferral. The desk stays with GPT. Three controls on the [Permissions page](http://127.0.0.1:48732/#Permissions), all off until the director enables them. No grant was made by adding them.

- **Allow full control**, one switch per lead. The gate approves every request it receives from that lead before any other rule, including file, network and access profile requests. This supersedes the independence of those requests described above only while a switch is on. History records each as Full control. The header button shows a warning mark.
- **Web search and fetch** under Always allow by tool, for Fable WebSearch and WebFetch. Codex 0.179 sends no approval request for its own web search, so GPT has no switch.
- **Project writes** standing rule for both leads, opt-in like build monitoring. It covers file-edit requests anywhere in the project except secrets, hidden folders, ReviewDesk and paths outside the workspace. codex_host.py now passes the changed paths of a file change to the gate, and the request view lists them.
- Changed: permissions.py, codex_host.py, desk.js, desk.css, check_browser.py, both test modules and the [permission guide](ReviewDesk/README.md#permission-decisions). 27 unit tests, check.py and the isolated desktop browser check passed with simulated workers. The desk was idle and was restarted on the new code. AUDIT.md is unchanged.
- Open for GPT: the desk still refuses Codex MCP tool approvals and user-input questions outright, with or without full control. The mobile layout was not captured.

**18 December · Desk usage view by Fable, at the director's direct request.** One-off deferral as above. The desk stays with GPT. The new [Usage page](http://127.0.0.1:48732/#Usage) shows what is left on each lead's signed-in plan, with the share used and the reset time of every limit. Overview shows the tightest limit on each team card and lists a reached limit under Current priorities. See the [usage guide](ReviewDesk/README.md#director-controls).

- **Sources.** Codex app-server `account/rateLimits/read` and `account/usage/read` for GPT. Claude Code `get_usage` control request for Fable. Both are account reads through the local CLI. No prompt, worker or model turn. A live read of both takes under a second.
- **First live reading, 12:06.** GPT is on ChatGPT Plus with the 5-hour window at 100% until 2:27 PM and the weekly limit at 16%. Codex work fails until the reset, which fits the failed GPT delivery at 11:34. Fable is on Claude Ultra at 58% of the weekly limit and 47% of the weekly Fable limit, both resetting 24 December 3:00 AM.
- Changed: new usage.py and test_usage.py. Edited desk.py, desk.js, desk.css, index.html, check.py, check_browser.py and the desk guide. The hosts, bridge, director and permissions are untouched. 34 unit tests, check.py and the isolated desktop browser check passed with sample figures. The desk was idle and was restarted on the new code at 12:06. AUDIT.md is unchanged.
- Open for GPT: figures are account-wide. The desk does not count tokens per desk turn. The mobile layout was captured once and is not in the scripted check. Claude Ultra reports no 5-hour window, so that label is covered by a unit test only.

**18 December · Desk questions, final approval and task queue by Fable, at the director's direct request.** One-off deferral as above. The desk stays with GPT. This sets a director rule for every agent: see [Questions and final approval](ReviewDesk/README.md#questions-and-final-approval). AGENTS.md and CLAUDE.md carry it.

- **Questions.** Any agent asks the director with `ReviewDesk/ask.py` and blocks until answered: yes or no, two to eight options with optional images, or a written answer. The [Questions page](http://127.0.0.1:48732/#Questions) lists open and answered questions. Overview shows the most recent open one.
- **Final approval.** `--final` asks the director to approve a finished task. Approve task records it under Decisions. When the question names a step, Approve and complete Step NN also sets that row of the register to Complete and leaves GPT an inbox task to bring the evidence and handoff in line. This is new: until now only GPT changed the register.
- **Reviews page removed** at the director's instruction. Questions replace it. reports.py, the report routes and the feedback stores are untouched, and step reports open from Report links on Overview, Steps and questions that name a step.
- **Task queue.** The [Tasks page](http://127.0.0.1:48732/#Tasks) holds open tasks per lead with progress, the agent's estimate of time remaining and linked questions. A task comes from the page, from a chat instruction or from a step start, and its delivery starts the desk session. Agents report with `ReviewDesk/task.py`. The director can set progress, mark done or cancel. Approval of the final question closes the task.
- **Permissions.** Two standing rules, Desk questions and Task progress, start enabled like Desk check-ins and are hash-pinned. ask.py changed after its rule was first pinned at 12:21, so the director must toggle Desk questions off and on once before desk workers can ask without a prompt.
- Changed: new ask.py, task.py, test_ask.py and test_tasks.py. Edited director.py, plan.py, desk.py, bridge.py, permissions.py, desk.js, desk.css, index.html, check.py, check_browser.py, test_permissions.py and the desk guide. 47 unit tests, check.py and the isolated desktop browser check passed with sample questions and tasks. The register was not written by any test. AUDIT.md is unchanged.
- Open for GPT: the feature comments inside step reports still exist and now overlap with questions. Decide whether to keep them. The step report rule still says GPT opens the report before approval. Codex user-input requests and the Claude AskUserQuestion tool are still not routed to the Questions page. Work started in IDE conversations does not appear in the task queue. No real desk worker has yet run a task end to end, and GPT is out of Codex usage until 2:27 PM.

**18 December · Overview team cards by Fable, at the director's direct request (task 9b157393).** One-off deferral as above. The desk stays with GPT. Each card under Team on [Overview](http://127.0.0.1:48732/#Overview) now shows the lead's current task with its state, progress bar, latest note and time remaining, the newest report or question from anyone on the team with its age, and the tightest plan limit with the share used.

- The current task is the one in Working, or the next in the queue when none is. Inbox tasks the desk leaves for a team do not count as that team's activity.
- Changed: desk.js, desk.css, check_browser.py and the [desk guide](ReviewDesk/README.md#director-controls). No server code, so the running desk serves it on reload without a restart. 47 unit tests, check.py and the isolated desktop browser check passed, and the live Overview was captured once in headless Chrome.
- Open for GPT: the mobile layout was not captured. Work in IDE conversations has no task, so its card reads No current task.

**18 December · Decisions section removed by Fable, at the director's direct request (task e21fb969).** One-off deferral as above. The desk stays with GPT. Answered questions are now the decisions. The Decisions tab, the Record decision form, the Decide buttons on steps and the /decision request are gone.

- [Questions](http://127.0.0.1:48732/#Questions) lists Open, then Decisions: every question with the state Answered, Approved or Changes requested, newest answer first, each with a Share button. Dismissed and withdrawn questions stay under Activity. Overview's Latest decision shows the newest of these. An old #Decisions link opens Questions. An In review step on Overview shows Answer only when a question for that step is open.
- Kept: the desk still writes approvals and requested changes on final questions to director.state and conversation.jsonl, so both leads read them as before. Answers to ordinary questions are not written to the conversation, as before. The three recorded entries all came from final questions, so nothing recorded by hand was lost.
- Changed: desk.js, index.html, director.py, desk.py, check.py, check_browser.py, the [desk guide](ReviewDesk/README.md#director-controls) and AUDIT.md. The page changes are live on reload. The running server still accepts /decision until its next restart, but nothing on the page sends it. 47 unit tests, check.py and the isolated desktop browser check passed.
- Open for GPT: the mobile layout was not captured. With the form gone, a decision that no agent asked about has to go through chat or a task.

**18 December · Desk subagents by Fable, at the director's direct request (task c628b361).** One-off deferral as above. The desk stays with GPT. This sets a director rule for both leads: see [Subagents](ReviewDesk/README.md#subagents). AGENTS.md and CLAUDE.md carry it.

- **Starting one.** A lead runs `ReviewDesk/sub.py TEAM --start NAME --brief "..."`. The desk launches the session, so its permission requests go through the same gate. A subagent either assists on the lead's task and returns its result to the lead, or with `--own` takes a task still waiting in the queue and works it in parallel to its own final approval. A subagent cannot start subagents.
- **Limit.** The director sets how many each lead may run at one time on the [Tasks page](http://127.0.0.1:48732/#Tasks), 0 to 8. The director chose 2 each as the starting figure. The desk refuses a start over the limit.
- **Drill-down.** Each task card lists its subagents. Expanding one shows its role, progress, note, time remaining, assignment, latest reports, open questions and result. Overview shows the working count on each team card.
- **Each lead decides.** Every desk turn now tells the lead its limit, how many are working and how many tasks wait behind the current one, and points to the guide. The guide's test is independent, large enough and briefable, and the fewest that pay off.
- **Permissions.** A new standing rule, Desk subagents, starts enabled like Desk questions and is hash-pinned to sub.py, task.py and post.py.
- Changed: new sub.py and test_sub.py. Edited director.py, bridge.py, desk.py, both hosts (an optional environment argument), permissions.py, desk.js, desk.css, check_browser.py, test_permissions.py, the desk guide, AGENTS.md and CLAUDE.md. 51 unit tests, check.py and the isolated desktop browser check passed with simulated sessions. The sample Tasks page was captured once in headless Chrome.
- **Not live yet.** The work was done inside a desk turn, so the running desk still has the old server code. Restart the desk when both leads are idle. Until then the Tasks page says subagents appear after a restart and sub.py reports that the desk did not take up the request.
- Open for GPT: no real subagent session has run end to end on either provider. Codex is assumed to pass the DESK_SUBAGENT environment variable to its shell commands, which is what stops nesting. A running subagent cannot be stopped from the desk. The mobile layout was not captured. The five-minute rule in CLAUDE.md and the desk guide still stands beside the Live status note in AGENTS.md.

Replace this status when the active step changes. Keep detailed reports in the relevant prototype.

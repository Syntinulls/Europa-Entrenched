# Step reports

[Step 06 filtration](http://127.0.0.1:48732/reports/06/) · [Open Step 06](Step-06/Open%20Report.cmd)

[Step 05 fabrication](http://127.0.0.1:48732/reports/05/) · [Open Step 05](Step-05/Open%20Report.cmd)

[Step 04 expedition](http://127.0.0.1:49204/Reports/Step-04/index.html) · [Open Step 04](Step-04/Open%20Report.cmd)

[Step 03 interactive study](http://127.0.0.1:49203/Reports/Step-03/index.html) · [Open Step 03](Step-03/Open%20Report.cmd)

[Step 02 playtest](http://127.0.0.1:49202/Reports/Step-02/index.html) · [Open Report.cmd](Step-02/Open%20Report.cmd) · [Static preview](Step-02/index.html)

Run Open Report.cmd with Python 3.11+ installed. The launcher opens the Windows default browser. The page reloads current files on refresh. Opening the HTML file directly only previews the report. If the helper exits after eight hours without requests or after a restart, reopen the launcher.

For each new step use the [Step 03 study](Step-03/index.html) as a layout reference for a full webpage covering GPT’s work only. Show every new or revised asset and visual inline. Fable’s review is the playable build. Use Step-NN, set the launcher step number and creative revision, and keep one article per feature with a unique stable ID. Never copy Feedback. For new prototypes carry over only the helper, stylesheet, client and launch pattern. The loopback port is 49000 plus 100 times the prototype number plus the step. Follow the [project rule](../../README.md#step-reports).

**Feedback.** Submission saves the comment in Step-NN/Feedback with a timestamp, step, package, feature and review status. The loopback helper immediately requests a separate read-only Codex review using the local sign-in. Requests are processed in order. Only the feature text, identifying context and submitted comment are sent. Images are not sent. Replies appear on the feature, survive refresh and do not edit the project. Retry a failed review from that feature. These files are excluded from Git and game builds. GPT checks this inbox at each checkpoint, records accepted work in the handoff and flags anything still unresolved.

Reports are for a trusted PC. There is no public network listener or Windows startup registration. Keep report evidence local to the prototype. Changes to the helper itself require a restart. For a local check use `python -B P02/Reports/check.py 2` at workspace root. The optional --review switch sends a synthetic Codex request using the account.

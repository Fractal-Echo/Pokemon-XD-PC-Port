# Battle form changes (second form after Mega Evolution)

Use [the special actions page](../modding/special-actions.md). Put an array in `battle/special_actions.json`; every entry is
`{"kind":"form","species":<starting form>,"item":<held item>,"result":<destination species>,"limit":<name>}`.

- Resolve all names from the installed tables. Define the destination species row (stats, ability, model), the item and the starting form first (a custom Mega: [add-pokemon-moves-items.md](../modding/add-pokemon-moves-items.md#custom-mega-evolutions)).
- Mega, then a second form: `species` = the Mega's species row, `item` = its stone, `result` = the new row. The menu then shows a "Change Form" row after the Mega.
- The change runs before attacks, keeps HP, lasts through switches until battle end. Entries with the same `limit` name share one use per battle; a unique name is an independent limit.
- Not offered online (protocol 16 unchanged). `kind` other than `form` is rejected. Duplicate species+item and form cycles reject the file.
- Test: matching item, wrong item, a second attempt, a switch out and back, the party after battle, a replay with the same mod. Never bundle an extracted model or a converted player pack.

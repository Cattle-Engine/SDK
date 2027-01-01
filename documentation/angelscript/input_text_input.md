---
title: Text Input
category: Input
subcategory: Text
tags:
- input
- text
- keyboard
- ime
order: 54
since: 0.1.0
stability: Stable
---

# Description
Controls the text input state used to collect composed and editing text
for user interfaces.


# CE::Input::Text

Registration priority: `100`

## Functions
### Begin
Return type: `void`

Begins text input, it is a good idea to stop these when not needed

### End
Return type: `void`

Ends text input

### GetFinalText
Return type: `string`

Gets the text/characters the user has actually typed in for the current frame

**Returns:**

The requested final text.

### GetEditingText
Return type: `string`

Gives the temp text the IME text that the user is working on

**Returns:**

The requested editing text.

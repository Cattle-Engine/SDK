---
title: Game State
category: Scripting
subcategory: Game State
tags:
- game-state
- state
- events
- subscription
order: 70
since: 0.1.0
stability: Stable
---

# Description
Provides access to the runtime game-state manager. Scripts can change state,
emit state events, inspect the active state, and subscribe to state changes.

Subscription callbacks use `const string& in state, const string& in event_name`.


# CE::GameState

Registration priority: `100`

## Functions
### ChangeState
Return type: `void`

Signature:
```angelscript
const string& in state_name
```

Changes the current game state

**Parameters:**

- `state_name`: The state name value.

### Emit
Return type: `void`

Signature:
```angelscript
const string& in event_name
```

Emits an event to happen in the current game state

**Parameters:**

- `event_name`: The event name value.

### GetState
Return type: `string`

Gets the current state name

**Returns:**

The requested state.

### IsState
Return type: `bool`

Signature:
```angelscript
const string& in state
```

Checks if the specified state is the current one.

**Parameters:**

- `state`: The state value.

**Returns:**

True when the condition is met; otherwise false.

### Subscribe
Return type: `int`

Signature:
```angelscript
const string& in state_name, const string& in event_name, StateEventCallback@ callback
```

Subscribes a script callback to an event in the specified game state. Returns an ID that can be used to unsubscribe.
You can use wildcards in the state/event name

**Parameters:**

- `state_name`: The state name value.
- `event_name`: The event name value.
- `callback`: The callback value.

**Returns:**

The resulting `int` value.

### Unsubscribe
Return type: `void`

Signature:
```angelscript
int subscription_id
```

Unsubscribes a previously registered state event callback using its subscription ID.

**Parameters:**

- `subscription_id`: The subscription id value.

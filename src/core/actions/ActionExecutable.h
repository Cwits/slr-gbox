// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "common/logger.h"

#include <atomic>
#include <functional>
#include <cassert>

namespace slr {

struct ControlContext;

enum class ActionState {
	Abort,
	Executing,
	Waiting,
	Finished
};

enum class ActionDirection {
	Forward,
	Backward
};

/*
enum class WaitingFor {
	AtomicConditional,
	ActionToFinish,
	UserResponse, //(atomic conditional as well??)
	Other
};
*/

struct Undoable;

struct ActionExecutable {
	/*
		if there is a need for more advanced logic or more actions than override tick and/or wait
	*/
	virtual void tick(ControlContext &ctx) {
		assert(_state == ActionState::Executing);
		assert(_step >= 0 && _step < _tasks.size());
		assert(_tasks[_step]);
		
		_tasks[_step](ctx);
		
	}

	virtual void wait(ControlContext &/*ctx*/) {
		assert(_state == ActionState::Waiting);
		assert(_conditional);

		if(_conditional->load(std::memory_order_acquire)) {
			_step = _nextStep;
			if(_condSuccess) _condSuccess();
			_state = ActionState::Executing;
		}
	}

	const ActionState &state() const { return _state; }
	const unsigned int &step() const { return _step; }
	const ActionDirection &direction() const { return _direction; }

	protected:
	std::array<std::function<void(ControlContext &ctx)>, 8> _tasks;

	void gotoStep(unsigned int step) { _step = step; }
	void exec() { _state = ActionState::Executing; }
	void waiting() { _state = ActionState::Waiting; }
	void abort() { _state = ActionState::Abort; }
	void finished() { _state = ActionState::Finished; }

	void waitUntil(std::atomic<bool> &cond, unsigned int nextStep, std::function<void()> succ = std::function<void()>{}) {
		_conditional = &cond;
		_nextStep = nextStep;
		_state = ActionState::Waiting;
		if(succ) _condSuccess = succ;
	}

	private:
	ActionState _state = ActionState::Executing;
	unsigned int _step = 0;

	std::atomic<bool> *_conditional = nullptr;
	std::function<void()> _condSuccess{};
	unsigned int _nextStep = 0;

	ActionDirection _direction = ActionDirection::Forward;

	friend class Undoable;
};

/*
	To make action undoable - 
		1. inherit public Undoable
		2. in executin stage and waiting use _direction, whete
			_direction == Forward means normal and redo behaviour(what action should do)
			_direction == Backward means what it should revert

	Check Project::CreateNewUnit and Project::DeleteUnit actions for example
*/
struct Undoable {
	virtual ~Undoable() = default;
	void undo(ControlContext &ctx, ActionExecutable *self) {
		self->_step = 1;
		self->_direction = ActionDirection::Backward;
		// self->setState(ActionState::Executing);
		self->_state = ActionState::Executing;
	}
	void redo(ControlContext &ctx, ActionExecutable *self) {
		self->_step = 1;
		self->_direction = ActionDirection::Forward;
		// self->setState(ActionState::Executing);
		self->_state = ActionState::Executing;
	}
};

}
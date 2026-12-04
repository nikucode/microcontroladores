#pragma once

#include <stdint.h>

enum class GestureState {
  REPOSO,
  FLEXION,
  CONTACTO,
  LIBERACION,
  ESPERA_REPOSO
};
enum class GestureEvent {
  NINGUNO,
  COMPLETA,
  SIN_CONTACTO,
  SIN_FLEXION,
  SIN_LIBERACION
};

struct GestureResult {
  GestureState state;
  GestureEvent event;
  bool flexActive;
  bool contactActive;
  uint32_t repetitions;
  uint32_t incomplete;
};

class ThresholdLatch {
public:
  ThresholdLatch(int enterThreshold, int exitThreshold)
      : enter_(enterThreshold), exit_(exitThreshold) {}

  bool update(int value) {
    const bool crossing = active_ ? value <= exit_ : value >= enter_;
    if (!crossing) consecutive_ = 0;
    else if (++consecutive_ >= 10) { active_ = !active_; consecutive_ = 0; }
    return active_;
  }

  void clear() { active_ = false; consecutive_ = 0; }

private:
  int enter_;
  int exit_;
  bool active_ = false;
  int consecutive_ = 0;
};

class FlexOnlyCounter {
public:
  FlexOnlyCounter(int enterThreshold, int exitThreshold)
      : flex_(enterThreshold, exitThreshold) {}

  bool update(int flexValue) {
    const bool active = flex_.update(flexValue);
    if (!armed_) {
      if (!active) armed_ = true;
      return false;
    }
    const bool completed = wasActive_ && !active;
    if (completed)
      ++count_;
    wasActive_ = active;
    return completed;
  }

  uint32_t count() const { return count_; }

  void invalidateAttempt() { flex_.clear(); wasActive_ = false; armed_ = false; }

private:
  ThresholdLatch flex_;
  bool wasActive_ = false;
  bool armed_ = true;
  uint32_t count_ = 0;
};

class GestureDetector {
public:
  GestureDetector(int flexEnter, int flexExit, int contactEnter,
                  int contactExit, uint32_t timeoutMs)
      : flex_(flexEnter, flexExit), contact_(contactEnter, contactExit),
        timeoutMs_(timeoutMs), flexExit_(flexExit), contactExit_(contactExit) {}

  GestureResult update(int flexValue, int contactValue, uint32_t nowMs) {
    const bool flexActive = flex_.update(flexValue);
    const bool contactActive = contact_.update(contactValue);
    GestureEvent event = GestureEvent::NINGUNO;

    // Tras encender, reiniciar o recalibrar, primero debe observarse reposo.
    // Así una entrada activa al arranque no crea un intento ficticio.
    if (!armed_) {
      if (flexValue <= flexExit_ && contactValue <= contactExit_ && !flexActive && !contactActive) {
        if (++restSamples_ >= 10) { armed_ = true; resetAttempt(); }
      } else {
        restSamples_ = 0;
        state_ = GestureState::ESPERA_REPOSO;
      }
      return result(event, flexActive, contactActive);
    }

    if (state_ == GestureState::ESPERA_REPOSO) {
      if (!flexActive && !contactActive)
        resetAttempt();
      return result(event, flexActive, contactActive);
    }

    if (!attemptActive_) {
      if (!flexActive && !contactActive) return result(event, flexActive, contactActive);
      attemptActive_ = true; attemptStartMs_ = nowMs;
    }
    seenFlex_ = seenFlex_ || flexActive;
    seenContact_ = seenContact_ || contactActive;
    validOrder_ = validOrder_ || (flexActive && contactActive); // demo: overlap
    if (uint32_t(nowMs - attemptStartMs_) >= timeoutMs_) {
      ++incomplete_; state_ = GestureState::ESPERA_REPOSO;
      return result(GestureEvent::SIN_LIBERACION, flexActive, contactActive);
    }
    if (!flexActive && !contactActive) {
      if (validOrder_) { ++repetitions_; event = GestureEvent::COMPLETA; }
      else { ++incomplete_; event = seenFlex_ ? GestureEvent::SIN_CONTACTO : GestureEvent::SIN_FLEXION; }
      resetAttempt();
    } else if (flexActive && contactActive) state_ = GestureState::CONTACTO;
    else if (validOrder_) state_ = GestureState::LIBERACION;
    else state_ = flexActive ? GestureState::FLEXION : GestureState::CONTACTO;

    return result(event, flexActive, contactActive);
  }

  // Descarta la secuencia en curso sin perder los totales confirmados.
  void invalidateAttempt() {
    flex_.clear(); contact_.clear(); resetAttempt(); armed_ = false; restSamples_ = 0;
    state_ = GestureState::ESPERA_REPOSO;
  }

private:
  GestureResult result(GestureEvent event, bool flexActive,
                       bool contactActive) const {
    return {state_,        event,        flexActive,
            contactActive, repetitions_, incomplete_};
  }

  void resetAttempt() {
    state_ = GestureState::REPOSO;
    attemptActive_ = false;
    seenFlex_ = false;
    seenContact_ = false;
    validOrder_ = false;
    invalidEvent_ = GestureEvent::SIN_FLEXION;
  }

  ThresholdLatch flex_;
  ThresholdLatch contact_;
  uint32_t timeoutMs_;
  int flexExit_, contactExit_;
  int restSamples_ = 0;
  GestureState state_ = GestureState::REPOSO;
  bool attemptActive_ = false;
  bool seenFlex_ = false;
  bool seenContact_ = false;
  bool validOrder_ = false;
  GestureEvent invalidEvent_ = GestureEvent::SIN_FLEXION;
  uint32_t attemptStartMs_ = 0;
  uint32_t repetitions_ = 0;
  uint32_t incomplete_ = 0;
  bool armed_ = false;
};

inline const char *stateName(GestureState state) {
  switch (state) {
  case GestureState::REPOSO:
    return "REPOSO";
  case GestureState::FLEXION:
    return "FLEXION";
  case GestureState::CONTACTO:
    return "CONTACTO";
  case GestureState::LIBERACION:
    return "LIBERACION";
  case GestureState::ESPERA_REPOSO:
    return "ESPERA_REPOSO";
  }
  return "DESCONOCIDO";
}

inline const char *eventName(GestureEvent event) {
  switch (event) {
  case GestureEvent::NINGUNO:
    return "NINGUNO";
  case GestureEvent::COMPLETA:
    return "COMPLETA";
  case GestureEvent::SIN_CONTACTO:
    return "SIN_CONTACTO";
  case GestureEvent::SIN_FLEXION:
    return "SIN_FLEXION";
  case GestureEvent::SIN_LIBERACION:
    return "SIN_LIBERACION";
  }
  return "DESCONOCIDO";
}

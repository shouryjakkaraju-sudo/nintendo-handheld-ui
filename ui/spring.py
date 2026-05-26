"""Spring physics for gel squish animations."""


class Spring:
    def __init__(self, value=0.0, stiffness=180.0, damping=14.0):
        self.value = value
        self.velocity = 0.0
        self.target = value
        self.stiffness = stiffness
        self.damping = damping

    def snap(self, v: float) -> None:
        self.value = self.target = v
        self.velocity = 0.0

    def set_target(self, t: float) -> None:
        self.target = t

    def update(self, dt: float) -> None:
        force = self.stiffness * (self.target - self.value) - self.damping * self.velocity
        self.velocity += force * dt
        self.value += self.velocity * dt

Sure! 😊 Let's solve this step by step.

### Step 1: Write the characteristic equation

For the ODE $y'' + 4y' + 13y = 0$, assume $y = e^{rx}$. Then:

$$r^2 + 4r + 13 = 0$$

### Step 2: Solve for \(r\)

Using the **quadratic formula**:

\[
r = \frac{-4 \pm \sqrt{16 - 52}}{2} = \frac{-4 \pm \sqrt{-36}}{2} = -2 \pm 3i
\]

So the roots are complex with $\alpha = -2$ and $\beta = 3$, which means:

- The solution oscillates
- It decays like $e^{-2x}$

**Final answer**

$$\boxed{y(x) = e^{-2x}\left(C_1\cos 3x + C_2\sin 3x\right)}$$

---

### Check with Lagrange

\begin{align*}
L &= T - V \\
  &= \frac{1}{2}m\dot{x}^2 + \frac{1}{2}M(\dot{x}+\ell\dot{\theta}\cos\theta)^2 - Mg\ell(1-\cos\theta) \\
\frac{d}{dt}\left(\frac{\partial L}{\partial \dot{q}}\right) &= \frac{\partial L}{\partial q}
\end{align*}

| n | $c_n$ | value |
|---|:---:|---|
| 1 | $\frac{2}{\pi}$ | 0.637 |
| 2 | $0$ | 0 |

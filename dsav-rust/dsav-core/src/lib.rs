//! Core library for DSAV - Data Structures & Algorithms Visualizer.
//!
//! This library provides educational implementations of fundamental data structures
//! and algorithms with built-in support for step-by-step visualization. All implementations
//! prioritize clarity and educational value over performance.

pub mod algorithms;
pub mod error;
pub mod state;
pub mod structures;
pub mod traits;

pub use error::{DsavError, Result};
pub use state::{ElementState, RenderElement, RenderState};
pub use traits::{Operation, Step, Visualizable};
